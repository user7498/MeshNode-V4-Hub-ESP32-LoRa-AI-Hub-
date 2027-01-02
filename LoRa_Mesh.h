#include <RadioLib.h>

#ifndef LORA_MESH_H
#define LORA_MESH_H

#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <RadioLib.h>
#include "mbedtls/aes.h"
#include "mbedtls/base64.h"
#include "mbedtls/ecp.h"
#include "mbedtls/ecdh.h"
#include "mbedtls/sha256.h"
#include "mbedtls/ccm.h"
#include "Config.h"
#include "NTP_Clock.h"
#include "AI_Bridge.h"
#include "DTN_Spool.h"

#define SZ_512  512
#define SZ_1024 1024
#define IDX_0   0
#define IDX_1   1
#define IDX_2   2
#define IDX_3   3
#define IDX_4   4
#define IDX_5   5
#define IDX_6   6
#define IDX_7   7
#define IDX_8   8
#define IDX_12  12
#define IDX_16  16

extern Module* loraHal;
class MeshSX1262 : public SX1262 {
public:
  MeshSX1262(Module* mod) : SX1262(mod) {}
  void applyFemRxPatch() {
    if (loraHal == nullptr) return;
    uint8_t val = loraHal->SPIreadRegister(0x08B5);
    loraHal->SPIwriteRegister(0x08B5, val | 0x01);
  }
};

static int meshRng(void*, unsigned char* out, size_t len) { esp_fill_random(out, len); return 0; }

void ensureMeshPkiKeys(bool forceNew = false) {
  uint8_t priv[SZ_32] = {0}, pub[SZ_32] = {0}; size_t dLen = 0;
  bool hasValid = !forceNew && strlen(cfg.loraPrivKey) >= 40 &&
    mbedtls_base64_decode(priv, SZ_32, &dLen, (const uint8_t*)cfg.loraPrivKey, strlen(cfg.loraPrivKey)) == 0 && dLen == SZ_32;
  if (!hasValid) { esp_fill_random(priv, SZ_32); priv[0] &= 248; priv[31] = (priv[31] & 127) | 64; }
  mbedtls_ecp_group grp; mbedtls_mpi d; mbedtls_ecp_point Q;
  mbedtls_ecp_group_init(&grp); mbedtls_mpi_init(&d); mbedtls_ecp_point_init(&Q);
  mbedtls_ecp_group_load(&grp, MBEDTLS_ECP_DP_CURVE25519);
  mbedtls_mpi_read_binary_le(&d, priv, SZ_32);
  mbedtls_ecp_mul(&grp, &Q, &d, &grp.G, meshRng, nullptr);
  mbedtls_mpi_write_binary_le(&Q.MBEDTLS_PRIVATE(X), pub, SZ_32);
  mbedtls_ecp_point_free(&Q); mbedtls_mpi_free(&d); mbedtls_ecp_group_free(&grp);
  size_t oLen = 0;
  mbedtls_base64_encode((uint8_t*)cfg.loraPrivKey, sizeof(cfg.loraPrivKey), &oLen, priv, SZ_32);
  mbedtls_base64_encode((uint8_t*)cfg.loraPubKey, sizeof(cfg.loraPubKey), &oLen, pub, SZ_32);
  if (!hasValid) saveConfig();
}
bool cryptMeshtasticPkc(bool encrypt, uint32_t pktId, uint32_t fromId, const uint8_t peerPub[SZ_32], const uint8_t* in, size_t inLen, uint8_t* out, size_t &outLen) {
  uint8_t priv[SZ_32], sh[SZ_32], aesKey[SZ_32]; size_t dLen = 0;
  if (mbedtls_base64_decode(priv, SZ_32, &dLen, (const uint8_t*)cfg.loraPrivKey, strlen(cfg.loraPrivKey)) != 0 || dLen != SZ_32) return false;
  mbedtls_ecp_group grp; mbedtls_mpi d, z; mbedtls_ecp_point Qp;
  mbedtls_ecp_group_init(&grp); mbedtls_mpi_init(&d); mbedtls_mpi_init(&z); mbedtls_ecp_point_init(&Qp);
  mbedtls_ecp_group_load(&grp, MBEDTLS_ECP_DP_CURVE25519);
  mbedtls_mpi_read_binary_le(&d, priv, SZ_32); mbedtls_mpi_read_binary_le(&Qp.MBEDTLS_PRIVATE(X), peerPub, SZ_32);
  mbedtls_mpi_lset(&Qp.MBEDTLS_PRIVATE(Z), 1);
  int rc = mbedtls_ecdh_compute_shared(&grp, &z, &Qp, &d, meshRng, nullptr);
  if (rc == 0) mbedtls_mpi_write_binary_le(&z, sh, SZ_32);
  mbedtls_ecp_point_free(&Qp); mbedtls_mpi_free(&z); mbedtls_mpi_free(&d); mbedtls_ecp_group_free(&grp);
  if (rc != 0) return false;
  mbedtls_sha256(sh, SZ_32, aesKey, 0);
  uint32_t exNonce = encrypt ? (uint32_t)esp_random() : 0;
  if (!encrypt) { if (inLen <= 12) return false; memcpy(&exNonce, &in[inLen - 4], 4); }
  uint8_t nonce[13] = {0};
  memcpy(&nonce[0], &pktId, 4); memcpy(&nonce[4], &exNonce, 4); memcpy(&nonce[8], &fromId, 4);
  mbedtls_ccm_context ccm; mbedtls_ccm_init(&ccm);
  mbedtls_ccm_setkey(&ccm, MBEDTLS_CIPHER_ID_AES, aesKey, 256);
  if (encrypt) {
    rc = mbedtls_ccm_encrypt_and_tag(&ccm, inLen, nonce, 13, nullptr, 0, in, out, &out[inLen], 8);
    memcpy(&out[inLen + 8], &exNonce, 4); outLen = inLen + 12;
  } else {
    size_t cLen = inLen - 12;
    rc = mbedtls_ccm_auth_decrypt(&ccm, cLen, nonce, 13, nullptr, 0, in, out, &in[cLen], 8);
    outLen = cLen;
  }
  mbedtls_ccm_free(&ccm); return (rc == 0);
}

SPIClass loraSpi(HSPI);
SPIClass loraSpi2(FSPI);
Module* loraHal = nullptr;
MeshSX1262* radio = nullptr;
Module* loraHal2 = nullptr;
PhysicalLayer* radio2 = nullptr;

static bool loraReady = false;
static volatile bool loraRxFlag = false;
static bool lora2Ready = false;
static volatile bool lora2RxFlag = false;

String getLora1BandTag() {
  if (!cfg.lora2Enabled || cfg.lora2ChipType == 0) return "LoRa";
  String d1 = String((int)cfg.loraFreq).substring(0, 1);
  String d2 = String((int)cfg.lora2Freq).substring(0, 1);
  return (d1 == d2) ? ("LoRa" + d1 + ".1") : ("LoRa" + d1);
}
String getLora2BandTag() {
  if (!cfg.loraEnabled || cfg.lora1ChipType == 0) return "LoRa";
  String d1 = String((int)cfg.loraFreq).substring(0, 1);
  String d2 = String((int)cfg.lora2Freq).substring(0, 1);
  return (d1 == d2) ? ("LoRa" + d2 + ".2") : ("LoRa" + d2);
}
const char* getLora1ChipName() { return (cfg.lora1ChipType == 2) ? "E22-400M" : ((cfg.lora1ChipType == 3) ? "SX1278" : "SX1262"); }
const char* getLora2ChipName() { return (cfg.lora2ChipType == 2) ? "E22-400M" : ((cfg.lora2ChipType == 3) ? "SX1278" : "SX1262"); }

#if defined(ESP8266) || defined(ESP32)
  ICACHE_RAM_ATTR
#endif
void onLora2Dio1Rise() { lora2RxFlag = true; }

WiFiClient mqttNetClient, mqttNetClient2, mqttNetClient3;
static unsigned long lastMqttAttemptMs = 0, lastMqtt2AttemptMs = 0, lastMqtt3AttemptMs = 0;
static unsigned long lastMqttPingMs = 0, lastMqtt2PingMs = 0, lastMqtt3PingMs = 0;

static const uint8_t MESH_DEF_KEY[IDX_16] = {
  0xd4, 0xf1, 0xbb, 0x3a, 0x20, 0x29, 0x07, 0x59,
  0xf0, 0xbc, 0xff, 0xab, 0xcf, 0x4e, 0x69, 0x01
};

#if defined(ESP8266) || defined(ESP32)
  ICACHE_RAM_ATTR
#endif
void onLoraDio1Rise() { loraRxFlag = true; }

uint32_t getOwnNodeNum() {
  uint64_t m = ESP.getEfuseMac();
  return __builtin_bswap32((uint32_t)(m >> 16));
}

String getOwnNodeId() {
  char buf[SZ_16]; snprintf(buf, sizeof(buf), "!%08x", getOwnNodeNum()); return String(buf);
}
static bool nodeDbDirty = false;
static unsigned long lastNodeDbSaveMs = 0;

void saveNodeDb(bool forceNow = false) {
  if (!forceNow && (!nodeDbDirty || millis() - lastNodeDbSaveMs < 60000UL)) return;
  nodeDbDirty = false; lastNodeDbSaveMs = millis();
  fs::FS* fs = getFlashFs();
  if (!fs) return;
  if (!fs->exists("/config")) fs->mkdir("/config");
  File f = fs->open("/config/nodedb.json", FILE_WRITE);
  if (!f) return;
  f.print("[");
  size_t cnt = 0;
  for (const auto &n : state.loraNodes) {
    if (n.id.length() < 2 || cnt >= 250) continue;
    if (cnt > 0) f.print(",");
    String sN = n.shortName; sN.replace("\"", "'");
    String lN = n.longName;  lN.replace("\"", "'");
    String aN = n.aliasName; aN.replace("\"", "'");
    String nt = n.note;      nt.replace("\"", "'");
    char pkB64[64] = {0}; size_t ol = 0;
    if (n.hasPubKey) mbedtls_base64_encode((uint8_t*)pkB64, sizeof(pkB64), &ol, n.pubKey, SZ_32);
    f.printf("{\"id\":\"%s\",\"sn\":\"%s\",\"ln\":\"%s\",\"al\":\"%s\",\"nt\":\"%s\",\"via\":\"%s\",\"lat\":%.7f,\"lon\":%.7f,\"alt\":%ld,\"rl\":%u,\"hw\":%u,\"hd\":%d,\"fv\":%d,\"mt\":%d,\"ig\":%d,\"sel\":%d,\"zn\":%u,\"br\":%u,\"ts\":%lu,\"num\":%lu,\"imp\":%d,\"pk\":\"%s\"}",
      n.id.c_str(), sN.c_str(), lN.c_str(), aN.c_str(), nt.c_str(), n.via.c_str(),
      n.lat, n.lon, (long)n.alt, n.role, n.hwModel, n.isHidden ? 1 : 0, n.isFavorite ? 1 : 0, n.isMuted ? 1 : 0, n.isIgnored ? 1 : 0, n.selectedForScreen ? 1 : 0, n.zoneTag, n.bridgeMode, (unsigned long)n.lastSeenEpoch, (unsigned long)n.ipNodeNum, n.isImported ? 1 : 0, pkB64);
    cnt++;
  }
  f.print("]");
  f.close();
}

void loadNodeDb() {
  fs::FS* fs = getFlashFs();
  if (!fs || !fs->exists("/config/nodedb.json")) return;
  File f = fs->open("/config/nodedb.json", FILE_READ);
  if (!f) return;
  String s = f.readString(); f.close();
  int p = 0;
  auto getStr = [&](const String &obj, const char* key) -> String {
    String k = "\"" + String(key) + "\":\""; int i = obj.indexOf(k); if (i < 0) return "";
    i += k.length(); int e = obj.indexOf("\"", i); return (e > i) ? obj.substring(i, e) : "";
  };
  auto getNum = [&](const String &obj, const char* key) -> double {
    String k = "\"" + String(key) + "\":"; int i = obj.indexOf(k); if (i < 0) return 0.0;
    i += k.length(); return atof(obj.substring(i, i + 20).c_str());
  };
  while (p < (int)s.length()) {
    int b1 = s.indexOf('{', p); if (b1 < 0) break;
    int b2 = s.indexOf('}', b1); if (b2 < 0) break;
    String obj = s.substring(b1, b2 + 1); p = b2 + 1;
    String id = getStr(obj, "id"); if (id.length() < 2 || id == getOwnNodeId()) continue;
    bool ex = false; for (const auto &x : state.loraNodes) if (x.id == id) { ex = true; break; }
    if (ex) continue;
    LoraNodeData nd; nd.id = id;
    nd.shortName = getStr(obj, "sn"); if (nd.shortName.length() == 0) nd.shortName = id.substring(id.length() > 4 ? id.length() - 4 : 0);
    nd.longName = getStr(obj, "ln"); nd.aliasName = getStr(obj, "al"); nd.note = getStr(obj, "nt");
    nd.via = getStr(obj, "via"); nd.lat = getNum(obj, "lat"); nd.lon = getNum(obj, "lon"); nd.alt = (int32_t)getNum(obj, "alt");
    nd.role = (uint8_t)getNum(obj, "rl"); nd.hwModel = (uint8_t)getNum(obj, "hw");
    nd.isHidden = (nd.role == 8); nd.isFavorite = ((int)getNum(obj, "fv") != 0);
    nd.isMuted = ((int)getNum(obj, "mt") != 0); nd.isIgnored = ((int)getNum(obj, "ig") != 0);
    nd.zoneTag = (uint8_t)getNum(obj, "zn"); nd.bridgeMode = (uint8_t)getNum(obj, "br");
    nd.lastSeenEpoch = (uint32_t)getNum(obj, "ts");
    nd.ipNodeNum = (uint32_t)getNum(obj, "num");
    nd.isImported = (nd.via == "IMPORT" || nd.via.length() == 0);
    String pkS = getStr(obj, "pk"); size_t dL = 0;
    if (pkS.length() >= 40 && mbedtls_base64_decode(nd.pubKey, SZ_32, &dL, (const uint8_t*)pkS.c_str(), pkS.length()) == 0 && dL == SZ_32) nd.hasPubKey = true;
    prefs.begin("mesh_ai_hub", true);
    String nvsSn = prefs.getString(nvsNodeKey("sn_", nd.id).c_str(), "");
    String nvsLn = prefs.getString(nvsNodeKey("ln_", nd.id).c_str(), "");
    String nvsAl = prefs.getString(nvsNodeKey("al_", nd.id).c_str(), "");
    uint8_t nvsRl = prefs.getUChar(nvsNodeKey("rl_", nd.id).c_str(), 0);
    prefs.end();
    if (nvsSn.length() > 0) nd.shortName = utf8Trunc4(nvsSn);
    if (nvsLn.length() > 0 && nd.longName.length() == 0) nd.longName = nvsLn;
    if (nvsAl.length() > 0) nd.aliasName = nvsAl;
    if (nvsRl > 0) nd.role = nvsRl;
    prefs.begin("mesh_nodes", true);
    String nvsSel = prefs.getString("sel_nodes", "");
    prefs.end();
    nd.selectedForScreen = ((int)getNum(obj, "sel") != 0) || (nvsSel.indexOf(id) >= 0) || (String(cfg.savedLoraIds).indexOf(id) >= 0);
    state.loraNodes.push_back(nd);
  }
}

void syncSavedLoraIds() {
  loadNodeDb();
  prefs.begin("mesh_nodes", true);
  String saved = prefs.getString("sel_nodes", "");
  prefs.end();
  if (saved.length() == 0) saved = String(cfg.savedLoraIds);
  int p = 0;
  while (p < (int)saved.length()) {
    int c = saved.indexOf(',', p);
    String id = (c >= 0) ? saved.substring(p, c) : saved.substring(p);
    id.trim();
    if (id.length() > 1) {
      bool found = false;
      for (auto &node : state.loraNodes) { if (node.id == id) { node.selectedForScreen = true; found = true; break; } }
      if (!found) {
        LoraNodeData nd; nd.id = id; nd.via = "";
        prefs.begin("mesh_ai_hub", true);
        String defSn = id.substring(id.length() > 4 ? id.length() - 4 : 0);
        nd.shortName = prefs.getString(("sn_" + id).c_str(), defSn);
        nd.longName = prefs.getString(("ln_" + id).c_str(), "");
        nd.aliasName = prefs.getString(("al_" + id).c_str(), "");
        nd.zoneTag = prefs.getUChar(("zn_" + id).c_str(), 0);
        nd.bridgeMode = prefs.getUChar(("br_" + id).c_str(), 0);
        nd.isHidden = prefs.getBool(("hd_" + id).c_str(), false);
        nd.isFavorite = prefs.getBool(("fv_" + id).c_str(), false);
        nd.isMuted = prefs.getBool(("mt_" + id).c_str(), false);
        nd.isIgnored = prefs.getBool(("ig_" + id).c_str(), false);
        nd.note = prefs.getString(("nt_" + id).c_str(), "");
        nd.role = prefs.getUChar(("rl_" + id).c_str(), 0);
        nd.hwModel = prefs.getUChar(("hw_" + id).c_str(), 0);
        if (prefs.getBytes(("pk_" + id).c_str(), nd.pubKey, SZ_32) == SZ_32) nd.hasPubKey = true;
        prefs.end();
        nd.selectedForScreen = true;
        state.loraNodes.push_back(nd);
      }
    }
    if (c < 0) break; else p = c + 1;
  }
}

void saveSelectedLoraIds() {
  String list = "";
  for (const auto &n : state.loraNodes) {
    if (n.selectedForScreen) { if (list.length() > 0) list += ","; list += n.id; }
  }
  prefs.begin("mesh_nodes", false);
  prefs.putString("sel_nodes", list);
  prefs.end();
}

void upsertLoraNode(const String &id, const String &sName, const String &via, float t, float h, float p, int rssi, float snr, const String &lName = "", bool isFallback = false, float wind = NAN, float light = NAN, float liquid = NAN) {
  if (id == getOwnNodeId() || id.length() < 2) return;
  bool isMqtt = via.startsWith("MQTT");
  bool isImp = (via == "IMPORT");
  time_t actLoc = getActiveLocalTime();
  time_t nowUtc = (actLoc > 0) ? (actLoc - cfg.gmtOffsetSec) : time(nullptr);
  uint32_t curEp = (nowUtc > 1700000000L) ? (uint32_t)nowUtc : 0;
  for (auto &n : state.loraNodes) {
    if (n.id == id) {
      prefs.begin("mesh_ai_hub", true);
      String customSn = prefs.getString(nvsNodeKey("sn_", id).c_str(), "");
      String customLn = prefs.getString(nvsNodeKey("ln_", id).c_str(), "");
      String customAl = prefs.getString(nvsNodeKey("al_", id).c_str(), "");
      prefs.end();
      bool nmChanged = false;
      if (customSn.length() > 0) { String tSn = utf8Trunc4(customSn); if (n.shortName != tSn) { n.shortName = tSn; nmChanged = true; } }
      else if (!isFallback && sName.length() > 0 && sName != "MESH" && n.shortName != sName) { n.shortName = utf8Trunc4(sName); nmChanged = true; }
      if (customAl.length() > 0) { n.aliasName = customAl; }
      if (lName.length() > 0 && n.longName != lName) { n.longName = lName; nmChanged = true; }
      else if (n.longName.length() == 0 && customLn.length() > 0) { n.longName = customLn; }
      if (nmChanged) { nodeDbDirty = true; prefs.begin("mesh_ai_hub", false); if (customSn.length() == 0) prefs.putString(nvsNodeKey("sn_", id).c_str(), n.shortName); if (n.longName.length() > 0) prefs.putString(nvsNodeKey("ln_", id).c_str(), n.longName); prefs.end(); }
      if (via.startsWith("LoRa")) {
        if (n.isImported) nodeDbDirty = true;
        n.isImported = false;
        bool hadMqtt = (n.via.indexOf("MQTT") >= 0);
        String bTag = (!cfg.lora2Enabled || cfg.lora2ChipType == 0) ? String("LoRa") : ((via.length() > 4) ? via : getLora1BandTag());
        if (cfg.lora2Enabled && cfg.lora2ChipType > 0) {
          String curBase = n.via; curBase.replace("/MQTT", "");
          if (curBase.startsWith("LoRa") && curBase.length() > 4 && curBase != bTag) {
            int dot = bTag.indexOf('.');
            bTag = (dot > 0) ? (bTag.substring(0, dot) + ".1/2") : String("LoRa8/4");
          }
        }
        n.via = hadMqtt ? (bTag + "/MQTT") : bTag;
        if (rssi != 0) n.rssi = rssi;
        if (snr != 0.0f) n.snr = snr;
        n.lastSeen = millis();
        if (curEp > 0) { n.lastSeenEpoch = curEp; nodeDbDirty = true; }
      } else if (isMqtt) {
        if (n.isImported) nodeDbDirty = true;
        n.isImported = false;
        String curBase = n.via; curBase.replace("/MQTT", "");
        bool wasLora = curBase.startsWith("LoRa");
        if (wasLora && (!cfg.lora2Enabled || cfg.lora2ChipType == 0)) curBase = "LoRa";
        n.via = wasLora ? (curBase + "/MQTT") : "MQTT";
        n.lastSeen = millis();
        if (curEp > 0) { n.lastSeenEpoch = curEp; nodeDbDirty = true; }
      }

 else {
        if (!isImp || n.via.length() == 0) n.via = via;
        if (rssi != 0) n.rssi = rssi;
        n.lastSeen = millis();
        if (!isImp) {
          if (n.isImported) nodeDbDirty = true;
          n.isImported = false;
          if (curEp > 0) { n.lastSeenEpoch = curEp; nodeDbDirty = true; }
        }
      }
      bool hasNewMeteo = (!isnan(t) || !isnan(h) || !isnan(p) || !isnan(wind) || !isnan(light) || !isnan(liquid));
      if (hasNewMeteo) n.lastMeteoMs = millis();
      if (!isnan(t)) n.temp = t;
      if (!isnan(h)) n.hum = h;
      if (!isnan(p)) n.press = p;
      if (!isnan(wind)) n.wind = wind;
      if (!isnan(light)) n.light = light;
      if (!isnan(liquid)) n.liquid = liquid;
      if (hasNewMeteo && (n.bridgeMode == 1 || n.bridgeMode == 3) && via != "LoRa" && !isMqtt) {
        extern void relayExternalSensorToLora(LoraNodeData &nd);
        relayExternalSensorToLora(n);
      }
      return;
    }
  }
  LoraNodeData nd;
  nd.id = id;
  nd.shortName = (sName.length() > 0) ? sName : id.substring(id.length() > 4 ? id.length() - 4 : 0);
  nd.longName = lName; nd.via = via;
  prefs.begin("mesh_ai_hub", true);
  nd.aliasName = prefs.getString(("al_" + id).c_str(), "");
  nd.zoneTag = prefs.getUChar(("zn_" + id).c_str(), 0);
  nd.bridgeMode = prefs.getUChar(("br_" + id).c_str(), 0);
  nd.isHidden = prefs.getBool(("hd_" + id).c_str(), false);
  nd.isFavorite = prefs.getBool(("fv_" + id).c_str(), false);
  nd.isMuted = prefs.getBool(("mt_" + id).c_str(), false);
  nd.isIgnored = prefs.getBool(("ig_" + id).c_str(), false);
  nd.note = prefs.getString(("nt_" + id).c_str(), "");
  nd.role = prefs.getUChar(("rl_" + id).c_str(), 0);
  nd.hwModel = prefs.getUChar(("hw_" + id).c_str(), 0);
  if (prefs.getBytes(("pk_" + id).c_str(), nd.pubKey, SZ_32) == SZ_32) nd.hasPubKey = true;
  prefs.end();
  nd.temp = t; nd.hum = h; nd.press = p;
  nd.wind = wind; nd.light = light; nd.liquid = liquid;
  nd.rssi = rssi; nd.snr = snr; nd.lastSeen = millis();
  nd.lastSeenEpoch = curEp;
  nd.isImported = isImp;
  nodeDbDirty = true;
  if (!isnan(t) || !isnan(h) || !isnan(p) || !isnan(wind) || !isnan(light) || !isnan(liquid)) nd.lastMeteoMs = millis();
  nd.selectedForScreen = (String(cfg.savedLoraIds).indexOf(id) >= 0);
  state.loraNodes.push_back(nd);
}

void addManualLoraNode(String id, String sName) {
  id.trim(); sName.trim();
  if (id.length() == 0) return;
  if (!id.startsWith("!") && id.indexOf(':') < 0) id = "!" + id;
  if (id.indexOf(':') >= 0) id.toUpperCase();
  upsertLoraNode(id, sName.length() > 0 ? sName : id, "MANUAL", NAN, NAN, NAN, 0, 0.0f);
  for (auto &n : state.loraNodes) if (n.id == id) n.selectedForScreen = true;
  saveSelectedLoraIds();
}
void mqttWriteUtf8(uint8_t* buf, int &pos, const char* str) {
  uint16_t len = strlen(str);
  buf[pos++] = (len >> 8) & 0xFF; buf[pos++] = len & 0xFF;
  memcpy(&buf[pos], str, len); pos += len;
}

bool mqttPublishRawTo(WiFiClient &cli, const char* baseTopic, const String &subTopic, const uint8_t* data, size_t dLen) {
  if (!cli.connected()) return false;
  String topic = String(baseTopic);
  int hashIdx = topic.indexOf('#');
  if (hashIdx >= 0) topic = topic.substring(0, hashIdx) + subTopic;
  else topic += "/" + subTopic;
  uint16_t tLen = topic.length(); uint32_t remLen = 2 + tLen + dLen;
  if (remLen > 480) return false;
  uint8_t pkt[SZ_512]; int pos = 0; pkt[pos++] = 0x30;
  do { uint8_t d = remLen % 128; remLen /= 128; if (remLen > 0) d |= 0x80; pkt[pos++] = d; } while (remLen > 0);
  pkt[pos++] = (tLen >> 8) & 0xFF; pkt[pos++] = tLen & 0xFF;
  memcpy(&pkt[pos], topic.c_str(), tLen); pos += tLen;
  memcpy(&pkt[pos], data, dLen); pos += dLen;
  return (cli.write(pkt, pos) == pos);
}

WiFiClient mqttNetEx[3];

void mqttPublishBytes(const String &subTopic, const uint8_t* data, size_t dLen) {
  if (cfg.mqttEnabled && state.mqttConnected && cfg.mqttBridgeLora) mqttPublishRawTo(mqttNetClient, cfg.mqttTopic, subTopic, data, dLen);
  if (cfg.mqtt2Enabled && state.mqtt2Connected && cfg.mqtt2BridgeLora) mqttPublishRawTo(mqttNetClient2, cfg.mqtt2Topic, subTopic, data, dLen);
  if (cfg.mqtt3Mode == 1 && state.mqtt3Connected && cfg.mqtt3BridgeLora) mqttPublishRawTo(mqttNetClient3, cfg.mqtt3Topic, subTopic, data, dLen);
  for (int m = 3; m < 6; m++) {
    if (cfg.mqttCh[m].enabled && cfg.mqttCh[m].bridgeLora && state.mqttExtraConn[m]) {
      mqttPublishRawTo(mqttNetEx[m - 3], cfg.mqttCh[m].topic, subTopic, data, dLen);
    }
  }
  if (localMqttSrvStarted && cfg.mqtt3BridgeLora) publishToLocalBrokerClients(String(cfg.mqttTopic) + "/" + subTopic, data, dLen);
}

void mqttPublishJson(const String &subTopic, const String &jsonStr) {
  mqttPublishBytes(subTopic, (const uint8_t*)jsonStr.c_str(), jsonStr.length());
}

void getActiveChannelKey(uint8_t outKey[IDX_16], uint8_t &outHash) {
  memcpy(outKey, MESH_DEF_KEY, IDX_16);
  String pskStr = String(cfg.loraChanPsk); pskStr.trim();
  if (pskStr.length() > 0 && pskStr != "AQ==") {
    uint8_t dec[SZ_64] = {0}; size_t dLen = 0;
    if (mbedtls_base64_decode(dec, sizeof(dec), &dLen, (const uint8_t*)pskStr.c_str(), pskStr.length()) == 0) {
      if (dLen == 1) {
        if (dec[IDX_0] == 0) memset(outKey, 0, IDX_16);
        else outKey[IDX_16 - 1] = MESH_DEF_KEY[IDX_16 - 1] + (dec[IDX_0] - 1);
      } else if (dLen >= 16) memcpy(outKey, dec, IDX_16);
    }
  }
  uint8_t h = 0;
  for (size_t i = 0; cfg.loraChanName[i] != 0; i++) h ^= (uint8_t)cfg.loraChanName[i];
  for (size_t i = 0; i < IDX_16; i++) h ^= outKey[i];
  outHash = h;
}

bool connectViaProxy(WiFiClient &cli, const char* dstHost, uint16_t dstPort, uint32_t timeoutMs = 1500, bool allowProxy = true) {
  if (!allowProxy || cfg.proxyType == 0 || strlen(cfg.proxyHost) == 0 || cfg.proxyPort == 0) {
    return cli.connect(dstHost, dstPort, timeoutMs);
  }

  const char* pName = (cfg.proxyType == 1) ? "HTTP" : ((cfg.proxyType == 2) ? "SOCKS4" : "SOCKS5");
  if (!cli.connect(cfg.proxyHost, cfg.proxyPort, timeoutMs)) {
    addSysLog("PROXY", String(pName) + " недоступен: " + String(cfg.proxyHost) + ":" + String(cfg.proxyPort));
    return false;
  }
  cli.setTimeout(2);
  if (cfg.proxyType == 1) {
    String req = "CONNECT " + String(dstHost) + ":" + String(dstPort) + " HTTP/1.1\r\nHost: " + String(dstHost) + ":" + String(dstPort) + "\r\n";
    if (strlen(cfg.proxyUser) > 0) {
      String cr = String(cfg.proxyUser) + ":" + String(cfg.proxyPass);
      char b64[96] = {0}; size_t ol = 0;
      mbedtls_base64_encode((uint8_t*)b64, sizeof(b64), &ol, (const uint8_t*)cr.c_str(), cr.length());
      req += "Proxy-Authorization: Basic " + String(b64) + "\r\n";
    }
    req += "\r\n";
    cli.print(req);
    unsigned long t0 = millis();
    while (millis() - t0 < timeoutMs && !cli.available()) delay(5);
    String resp = cli.readStringUntil('\n'); resp.trim();
    while (cli.available()) cli.read();
    bool ok = (resp.indexOf(" 200") > 0);
    addSysLog("PROXY", "HTTP CONNECT -> " + String(dstHost) + ":" + String(dstPort) + (ok ? " OK" : (" Ошибка: " + resp)));
    if (!ok) cli.stop();
    return ok;
  } else if (cfg.proxyType == 2) {
    uint8_t pkt[128]; int p = 0;
    pkt[p++] = 0x04; pkt[p++] = 0x01;
    pkt[p++] = (dstPort >> 8) & 0xFF; pkt[p++] = dstPort & 0xFF;
    pkt[p++] = 0x00; pkt[p++] = 0x00; pkt[p++] = 0x00; pkt[p++] = 0x01;
    size_t uL = strlen(cfg.proxyUser); if (uL > 0) { memcpy(&pkt[p], cfg.proxyUser, uL); p += uL; }
    pkt[p++] = 0x00;
    size_t hL = strlen(dstHost); memcpy(&pkt[p], dstHost, hL); p += hL; pkt[p++] = 0x00;
    cli.write(pkt, p);
    unsigned long t0 = millis();
    while (millis() - t0 < timeoutMs && cli.available() < 8) delay(5);
    if (cli.available() < 8) { cli.stop(); addSysLog("PROXY", "SOCKS4 таймаут ответа"); return false; }
    uint8_t r[8]; cli.read(r, 8);
    bool ok = (r[1] == 0x5A);
    addSysLog("PROXY", "SOCKS4 -> " + String(dstHost) + ":" + String(dstPort) + (ok ? " OK" : (" Ошибка 0x" + String(r[1], HEX))));
    if (!ok) cli.stop();
    return ok;
  } else if (cfg.proxyType == 3) {
    bool hasAuth = (strlen(cfg.proxyUser) > 0);
    uint8_t gr[4] = { 0x05, (uint8_t)(hasAuth ? 2 : 1), 0x00, 0x02 };
    cli.write(gr, hasAuth ? 4 : 3);
    unsigned long t0 = millis();
    while (millis() - t0 < timeoutMs && cli.available() < 2) delay(5);
    if (cli.available() < 2) { cli.stop(); addSysLog("PROXY", "SOCKS5 таймаут приветствия"); return false; }
    uint8_t m[2]; cli.read(m, 2);
    if (m[0] != 0x05 || m[1] == 0xFF) { cli.stop(); addSysLog("PROXY", "SOCKS5 отказ метода авторизации"); return false; }
    if (m[1] == 0x02) {
      uint8_t ap[64]; int a = 0; uint8_t uL = strlen(cfg.proxyUser), pL = strlen(cfg.proxyPass);
      ap[a++] = 0x01; ap[a++] = uL; memcpy(&ap[a], cfg.proxyUser, uL); a += uL;
      ap[a++] = pL; memcpy(&ap[a], cfg.proxyPass, pL); a += pL;
      cli.write(ap, a);
      t0 = millis(); while (millis() - t0 < timeoutMs && cli.available() < 2) delay(5);
      uint8_t ar[2] = {0}; if (cli.available() >= 2) cli.read(ar, 2);
      if (ar[1] != 0x00) { cli.stop(); addSysLog("PROXY", "SOCKS5 неверный логин/пароль"); return false; }
    }
    uint8_t hL = strlen(dstHost), rq[96]; int q = 0;
    rq[q++] = 0x05; rq[q++] = 0x01; rq[q++] = 0x00; rq[q++] = 0x03; rq[q++] = hL;
    memcpy(&rq[q], dstHost, hL); q += hL;
    rq[q++] = (dstPort >> 8) & 0xFF; rq[q++] = dstPort & 0xFF;
    cli.write(rq, q);
    t0 = millis(); while (millis() - t0 < timeoutMs && cli.available() < 4) delay(5);
    if (cli.available() < 4) { cli.stop(); addSysLog("PROXY", "SOCKS5 таймаут туннеля до " + String(dstHost)); return false; }
    uint8_t cr[16]; int nR = cli.read(cr, sizeof(cr));
    bool ok = (nR >= 4 && cr[1] == 0x00);
    if (!ok) { addSysLog("PROXY", "SOCKS5 -> " + String(dstHost) + ":" + String(dstPort) + " Ошибка код=" + String(nR >= 2 ? cr[1] : -1)); cli.stop(); }
    return ok;

  }
  return false;
}

void connectMqttBroker() {
  if (!cfg.mqttEnabled || WiFi.status() != WL_CONNECTED || strlen(cfg.mqttServer) == 0) { state.mqttConnected = false; return; }
  if (!checkRealInternet()) { state.mqttConnected = false; return; }
  if (mqttNetClient.connected()) { state.mqttConnected = true; return; }
  static bool mq1ErrLogged = false;
  if (lastMqttAttemptMs > 0 && (millis() - lastMqttAttemptMs < 60000UL)) return;
  lastMqttAttemptMs = millis();
  bool usePrx1 = cfg.mqttCh[0].useProxy || ((cfg.proxyRouteMask & 0x01) != 0);
  if (!connectViaProxy(mqttNetClient, cfg.mqttServer, cfg.mqttPort, 2000, usePrx1)) {
    if (!mq1ErrLogged) { mq1ErrLogged = true; addSysLog("MQTT", "Ошибка TCP/Proxy подключения к " + String(cfg.mqttServer)); }
    state.mqttConnected = false; return;
  }
  mq1ErrLogged = false;

  uint8_t pkt[SZ_256]; int pos = 0;
  pkt[pos++] = 0x10; pkt[pos++] = 0; pkt[pos++] = 0x00; pkt[pos++] = 0x04;
  pkt[pos++] = 'M'; pkt[pos++] = 'Q'; pkt[pos++] = 'T'; pkt[pos++] = 'T'; pkt[pos++] = 0x04;
  bool hasAuth = (strlen(cfg.mqttUser) > 0);
  pkt[pos++] = hasAuth ? 0xC2 : 0x02; pkt[pos++] = 0x00; pkt[pos++] = 0x3C;
  String cid = "Mesh_" + getOwnNodeId().substring(1) + "_1";
  mqttWriteUtf8(pkt, pos, cid.c_str());
  if (hasAuth) { mqttWriteUtf8(pkt, pos, cfg.mqttUser); mqttWriteUtf8(pkt, pos, cfg.mqttPass); }
  pkt[IDX_1] = pos - 2; mqttNetClient.write(pkt, pos); delay(80);
  if (mqttNetClient.available() >= 4) {
    uint8_t ack[SZ_16]; mqttNetClient.read(ack, 4);
    if (ack[IDX_0] == 0x20 && ack[IDX_3] == 0x00) {
      state.mqttConnected = true; lastMqttPingMs = millis();
      addSysLog("MQTT", "Подключено к " + String(cfg.mqttServer) + ", топик: " + String(cfg.mqttTopic));
      uint8_t sub[SZ_256]; int sPos = 0; sub[sPos++] = 0x82; sub[sPos++] = 0; sub[sPos++] = 0x00; sub[sPos++] = 0x01;
      String subTop = String(cfg.mqttTopic); subTop.trim();
      int s1 = subTop.indexOf('/'), s2 = (s1 > 0) ? subTop.indexOf('/', s1 + 1) : -1;
      if (cfg.mqttMaxDistKm >= 0 && subTop.startsWith("msh/") && s2 > s1) subTop = subTop.substring(0, s2 + 1) + "#";
      else if (!subTop.endsWith("#")) { if (!subTop.endsWith("/")) subTop += "/"; subTop += "#"; }
      mqttWriteUtf8(sub, sPos, subTop.c_str()); sub[sPos++] = 0x00; sub[IDX_1] = sPos - 2;
      mqttNetClient.write(sub, sPos); return;
    }
  }
  mqttNetClient.stop(); state.mqttConnected = false;
}
void cryptMeshtasticPayload(uint32_t pktId, uint32_t fromId, const uint8_t* in, uint8_t* out, size_t len) {
  uint8_t key[IDX_16], chHash = 0; getActiveChannelKey(key, chHash);
  uint8_t nonce[IDX_16] = {0}; memcpy(&nonce[IDX_0], &pktId, 4); memcpy(&nonce[IDX_8], &fromId, 4);
  size_t ncOff = 0; uint8_t streamBlk[IDX_16] = {0};
  mbedtls_aes_context aes; mbedtls_aes_init(&aes);
  mbedtls_aes_setkey_enc(&aes, key, 128);
  mbedtls_aes_crypt_ctr(&aes, len, &ncOff, nonce, streamBlk, in, out);
  mbedtls_aes_free(&aes);
}

void pbWriteVarint(uint8_t* b, int &p, uint32_t val) {
  while (val >= 0x80) { b[p++] = (uint8_t)((val & 0x7F) | 0x80); val >>= 7; }
  b[p++] = (uint8_t)val;
}

uint32_t pbReadVarint(const uint8_t* b, size_t len, size_t &idx) {
  uint32_t res = 0; int shift = 0;
  while (idx < len && shift < 32) {
    uint8_t byteVal = b[idx++]; res |= (uint32_t)(byteVal & 0x7F) << shift;
    if ((byteVal & 0x80) == 0) break; shift += 7;
  }
  return res;
}

void sendMeshtasticFrame(uint32_t toNode, uint8_t portnum, const uint8_t* payload, size_t pLen, bool wantResp, uint32_t reqId = 0, uint32_t replyId = 0, bool isEmoji = false);
void sendMeshtasticNodeInfo(bool wantResp, uint32_t toNode, uint32_t reqId);
void sendMeshtasticPosition(bool wantResp, uint32_t toNode, uint32_t reqId);
void sendMeshtasticTelemetry(bool isEnv, uint32_t toNode, uint32_t reqId);

void decodeMeshtasticData(uint32_t fromNode, uint32_t toNode, const uint8_t* plain, size_t cLen, const String &via, int rssi, float snr, uint32_t pktId = 0, bool wantAck = false) {
  if (fromNode == 0 || fromNode == 0xFFFFFFFF || fromNode == getOwnNodeNum()) return;
  char idBuf[SZ_16]; snprintf(idBuf, sizeof(idBuf), "!%08x", fromNode);
  String nodeId = String(idBuf), shortTag = nodeId.substring(nodeId.length() - 4);
  upsertLoraNode(nodeId, shortTag, via, NAN, NAN, NAN, rssi, snr, "", true);
  uint32_t portnum = 0, replyId = 0, isEmoji = 0; bool wantResp = false; const uint8_t* payPtr = nullptr; size_t payLen = 0, i = 0;
  while (i < cLen) {
    uint32_t tag = pbReadVarint(plain, cLen, i); uint32_t f = tag >> 3, w = tag & 7;
    if (w == 0) {
      uint32_t v = pbReadVarint(plain, cLen, i);
      if (f == 1) portnum = v; else if (f == 3) wantResp = (v != 0); else if (f == 7) isEmoji = v;
    } else if (w == 2) {
      uint32_t l = pbReadVarint(plain, cLen, i); if (i + l <= cLen) { if (f == 2) { payPtr = &plain[i]; payLen = l; } i += l; } else break;
    } else if (w == 5) {
      if (f == 6 && i + 4 <= cLen) memcpy(&replyId, &plain[i], 4);
      i += 4;
    } else if (w == 1) i += 8; else break;
  }

  if (portnum == 5 && payPtr && payLen >= 2) {
    uint32_t errCode = 0; size_t rp = 0;
    while (rp < payLen) { uint32_t t = pbReadVarint(payPtr, payLen, rp); if ((t & 7) == 0) { uint32_t v = pbReadVarint(payPtr, payLen, rp); if ((t >> 3) == 3) errCode = v; } else break; }
    addSysLog("MESH-PKT", nodeId + " port=5 (ACK/ERR=" + String(errCode) + ") via=" + via);
  } else {
    addSysLog("MESH-PKT", nodeId + " port=" + String(portnum) + " len=" + String(payLen) + " via=" + via);
  }
  if (toNode == getOwnNodeNum() && pktId > 0) {
    if (portnum == 70) {
      uint8_t tr[SZ_64]; int tp = 0;
      if (payPtr && payLen > 0 && payLen < 48) { memcpy(tr, payPtr, payLen); tp = payLen; }
      tr[tp++] = 0x12; tr[tp++] = 0x01; tr[tp++] = (uint8_t)((int8_t)lroundf(snr * 4.0f));
      sendMeshtasticFrame(fromNode, 70, tr, tp, false, pktId);
    } else if (wantResp) {
      if (portnum == 4) sendMeshtasticNodeInfo(false, fromNode, pktId);
      else if (portnum == 3) sendMeshtasticPosition(false, fromNode, pktId);
      else if (portnum == 67) sendMeshtasticTelemetry((payPtr && payLen > 0 && payPtr[0] == 0x1A), fromNode, pktId);
    } else if (wantAck) {
      uint8_t ack[4] = { 0x18, 0x00 }; sendMeshtasticFrame(fromNode, 5, ack, 2, false, pktId);
    }
  }

  String sName = shortTag; bool hasKnownName = false, isIgn = false, isMut = false;
  for (const auto &n : state.loraNodes) {
    if (n.id == nodeId) {
      sName = (n.aliasName.length() > 0) ? n.aliasName : n.shortName;
      hasKnownName = (n.longName.length() > 0 || (n.shortName.length() > 0 && n.shortName != shortTag));
      isIgn = n.isIgnored; isMut = n.isMuted;
      break;
    }
  }
  if ((portnum == 1 || portnum == 66) && payPtr && payLen > 0) {
    if (isIgn) return;
    bool isDm = (toNode == getOwnNodeNum());
    if (toNode == 0xFFFFFFFF || isDm) {
      String msg = ""; for (size_t k = 0; k < payLen; k++) msg += (char)payPtr[k];
      if (isEmoji == 1 && replyId > 0) {
        addChatReaction(replyId, msg);
        return;
      }
      uint8_t vBit = (via == "MQTT6") ? 128 : ((via == "MQTT5") ? 64 : ((via == "MQTT4") ? 32 : ((via == "MQTT3") ? 8 : ((via == "MQTT2") ? 4 : (via.startsWith("MQTT") ? 2 : ((via == getLora2BandTag()) ? 16 : 1))))));
      if (isDm && via.startsWith("LoRa")) { extern void tryUnlockAdminByLora(int rssi, const String &msgText); tryUnlockAdminByLora(rssi, msg); }
      String chatPeer = isDm ? nodeId : String("broadcast");
      addChatMessage(sName, msg, true, vBit, chatPeer, pktId);
      if (isMut) state.newChatAlert = false;
      if (cfg.forwardLoraToVoice && !isMut) forwardTextToPcGateway(sName, msg, true);
      const char* stNm = (via == "MQTT3") ? "mq3" : ((via == "MQTT2") ? "mq2" : (via.startsWith("MQTT") ? "mq1" : "lora"));
      uint8_t s1 = (via == "MQTT" || via == "MQTT1") ? 1 : 0;
      uint8_t s2 = (via == "MQTT2") ? 1 : 0;
      uint8_t s3 = (via == "MQTT3") ? 1 : 0;
      uint8_t sl = via.startsWith("LoRa") ? 1 : 0;
      uint32_t origTs = (uint32_t)(getActiveLocalTime() - cfg.gmtOffsetSec);
      recordDtnPacket(stNm, pktId ? pktId : (uint32_t)random(100000, 99999999), origTs, via, sName, isDm ? getOwnNodeId() : "broadcast", msg, "", s1, s2, s3, sl);
    }
  }

 else if ((portnum == 4 || portnum == 73) && payPtr && payLen > 0) {
    String sn = "", ln = ""; size_t u = 0; uint8_t pk[SZ_32]; bool hasPk = false; uint8_t nRole = 0, nHw = 0;
    while (u < payLen) {
      uint32_t tag = pbReadVarint(payPtr, payLen, u); uint32_t f = tag >> 3, w = tag & 7;
      if (w == 2) {
        uint32_t l = pbReadVarint(payPtr, payLen, u);
        if (u + l <= payLen) {
          if (f == 2 && l <= 64) { for (size_t k = 0; k < l; k++) if (payPtr[u + k] >= 0x20) ln += (char)payPtr[u + k]; }
          else if (f == 3 && l <= 32) { for (size_t k = 0; k < l; k++) if (payPtr[u + k] >= 0x20) sn += (char)payPtr[u + k]; }
          else if (f == 8 && l == SZ_32) { memcpy(pk, &payPtr[u], SZ_32); hasPk = true; }
          u += l;
        } else break;
      } else if (w == 0) { uint32_t v = pbReadVarint(payPtr, payLen, u); if (f == 5) nHw = (uint8_t)v; else if (f == 7) nRole = (uint8_t)v; }
      else if (w == 5) u += 4; else if (w == 1) u += 8; else break;
    }
    sn.trim(); ln.trim();
    if (sn.length() == 0 && ln.length() > 0) sn = ln.substring(0, min((int)ln.length(), 4));
    if (sn.length() > 0 || ln.length() > 0 || hasPk) upsertLoraNode(nodeId, sn, via, NAN, NAN, NAN, rssi, snr, ln);
    for (auto &n : state.loraNodes) {
      if (n.id == nodeId) {
        n.role = nRole; if (nHw > 0) n.hwModel = nHw; if (nRole == 8) n.isHidden = true;
        if (hasPk) { memcpy(n.pubKey, pk, SZ_32); n.hasPubKey = true; }
        prefs.begin("mesh_ai_hub", false);
        prefs.putUChar(("rl_" + nodeId).c_str(), n.role);
        prefs.putUChar(("hw_" + nodeId).c_str(), n.hwModel);
        prefs.putBool(("hd_" + nodeId).c_str(), n.isHidden);
        if (hasPk) prefs.putBytes(("pk_" + nodeId).c_str(), pk, SZ_32);
        prefs.end();
        if (via == "LoRa" && (millis() - n.lastTelReqMs > 300000UL || n.lastTelReqMs == 0)) {
          n.lastTelReqMs = millis();
          uint8_t eReq[2] = { 0x1A, 0x00 }; sendMeshtasticFrame(fromNode, 67, eReq, 2, true, 0);
        }
        break;
      }
    }
  }
  if (portnum == 67 && payPtr && payLen > 0) {
    float t = NAN, h = NAN, p = NAN, wnd = NAN, lgt = NAN, bVolts = 0.0f; int bPct = -1; uint32_t tUtc = 0; size_t u = 0;
    while (u < payLen) {
      uint32_t tag = pbReadVarint(payPtr, payLen, u); uint32_t f = tag >> 3, w = tag & 7;
      if (w == 5 && f == 1 && u + 4 <= payLen) { memcpy(&tUtc, &payPtr[u], 4); u += 4; }
      else if (w == 2 && f == 2) {
        uint32_t l = pbReadVarint(payPtr, payLen, u); size_t endD = u + l;
        while (u < endD && u < payLen) {
          uint32_t dt = pbReadVarint(payPtr, payLen, u); uint32_t df = dt >> 3, dw = dt & 7;
          if (dw == 0 && df == 1) bPct = (int)pbReadVarint(payPtr, payLen, u);
          else if (dw == 5 && df == 2 && u + 4 <= payLen) { memcpy(&bVolts, &payPtr[u], 4); u += 4; }
          else if (dw == 0) pbReadVarint(payPtr, payLen, u); else if (dw == 5) u += 4; else if (dw == 2) u += pbReadVarint(payPtr, payLen, u); else break;
        }
      } else if (w == 2 && f == 3) {
        uint32_t l = pbReadVarint(payPtr, payLen, u); size_t endE = u + l;
        while (u < endE && u < payLen) {
          uint32_t et = pbReadVarint(payPtr, payLen, u); uint32_t ef = et >> 3, ew = et & 7;
          if (ew == 5 && u + 4 <= payLen) {
            float fv; memcpy(&fv, &payPtr[u], 4); u += 4;
            if (ef == 1) t = fv; else if (ef == 2) h = fv; else if (ef == 3) p = fv * 0.750062f; else if (ef == 4) { for (auto &n : state.loraNodes) if (n.id == nodeId) n.gasRes = fv; } else if (ef == 11) lgt = fv; else if (ef == 12) wnd = fv;
          } else if (ew == 0) { uint32_t iv = pbReadVarint(payPtr, payLen, u); if (ef == 13) { for (auto &n : state.loraNodes) if (n.id == nodeId) n.windDir = (int)(iv % 360); } else if (ef == 7) { for (auto &n : state.loraNodes) if (n.id == nodeId) n.iaq = (int)iv; } }
          else if (ew == 2) u += pbReadVarint(payPtr, payLen, u); else break;
        }
      } else if (w == 0) pbReadVarint(payPtr, payLen, u); else if (w == 2) u += pbReadVarint(payPtr, payLen, u); else if (w == 5) u += 4; else if (w == 1) u += 8; else break;
    }
    upsertLoraNode(nodeId, "", via, t, h, p, rssi, snr, "", false, wnd, lgt);
    if (bPct >= 0 || bVolts > 0.1f) {
      for (auto &n : state.loraNodes) if (n.id == nodeId) { if (bPct >= 0) n.batPct = bPct; if (bVolts > 0.1f) n.batVolts = bVolts; if (n.lastMeteoMs == 0) n.lastMeteoMs = millis(); break; }
    }
  } else if (portnum == 71 && payPtr && payLen > 0) {
    size_t u = 0;
    while (u < payLen) {
      uint32_t tag = pbReadVarint(payPtr, payLen, u); uint32_t f = tag >> 3, w = tag & 7;
      if (w == 2 && f == 4) {
        uint32_t l = pbReadVarint(payPtr, payLen, u); size_t endN = u + l; uint32_t nbNum = 0; float nbSnr = 0.0f;
        while (u < endN && u < payLen) {
          uint32_t nt = pbReadVarint(payPtr, payLen, u); uint32_t nf = nt >> 3, nw = nt & 7;
          if (nw == 0 && nf == 1) nbNum = pbReadVarint(payPtr, payLen, u);
          else if (nw == 5 && nf == 2 && u + 4 <= payLen) { memcpy(&nbSnr, &payPtr[u], 4); u += 4; }
          else if (nw == 0) pbReadVarint(payPtr, payLen, u); else if (nw == 5) u += 4; else if (nw == 2) u += pbReadVarint(payPtr, payLen, u); else break;
        }
        if (nbNum != 0 && nbNum != 0xFFFFFFFF && nbNum != getOwnNodeNum()) {
          char nbBuf[SZ_16]; snprintf(nbBuf, sizeof(nbBuf), "!%08x", nbNum); String nbId = String(nbBuf);
          upsertLoraNode(nbId, nbId.substring(nbId.length() - 4), via, NAN, NAN, NAN, 0, nbSnr, "", true);
        }
      } else if (w == 0) pbReadVarint(payPtr, payLen, u); else if (w == 2) u += pbReadVarint(payPtr, payLen, u); else if (w == 5) u += 4; else if (w == 1) u += 8; else break;
    }
  } else if (portnum == 3 && payPtr && payLen > 0) {
    int32_t latI = 0, lonI = 0, altI = 0; uint32_t rxUtc = 0; size_t u = 0;
    while (u < payLen) {
      uint32_t tag = pbReadVarint(payPtr, payLen, u); uint32_t f = tag >> 3, w = tag & 7;
      if (w == 5 && u + 4 <= payLen) {
        uint32_t v; memcpy(&v, &payPtr[u], 4); u += 4;
        if (f == 1) latI = (int32_t)v; else if (f == 2) lonI = (int32_t)v; else if (f == 4) rxUtc = v;
      } else if (w == 0) {
        uint32_t v = pbReadVarint(payPtr, payLen, u);
        if (f == 3) altI = (int32_t)v; else if (f == 4) rxUtc = v;
      } else if (w == 2) u += pbReadVarint(payPtr, payLen, u); else break;
    }
      if (rxUtc > 1700000000UL) {
      state.loraEpoch = (time_t)rxUtc; state.lastLoraSyncMs = millis();
      if (state.gpsEpoch == 0 && state.netEpoch == 0) state.timeSrcAuto = 3;
    }
      if (latI != 0 || lonI != 0) {
      double nLat = latI / 10000000.0, nLon = lonI / 10000000.0;
      if (via.startsWith("MQTT") && cfg.mqttMaxDistKm > 0) {
        double dLat = (nLat - state.curLat) * 111.32;
        double dLon = (nLon - state.curLon) * 111.32 * cos(state.curLat * 0.0174533);
        if (sqrt(dLat * dLat + dLon * dLon) > (double)cfg.mqttMaxDistKm) return;
      }
      upsertLoraNode(nodeId, "", via, NAN, NAN, NAN, rssi, snr, "", via.startsWith("MQTT"));
      for (auto &n : state.loraNodes) {
        if (n.id == nodeId) { n.lat = nLat; n.lon = nLon; n.alt = altI; nodeDbDirty = true; break; }
      }
    }

  }
}
void parseMqttJsonPacket(const char* jsonBuf, size_t len, const char* viaLabel = "MQTT") {
  if (!cfg.loraChanDownlink || len < 15) return;
  String s = String(jsonBuf);
  auto jStr = [&](const char* k) -> String {
    String pat = "\"" + String(k) + "\":\"";
    int i = s.indexOf(pat); if (i < 0) return "";
    i += pat.length(); int e = s.indexOf("\"", i);
    return (e > i) ? s.substring(i, e) : "";
  };
  auto jNum = [&](const char* k) -> double {
    String pat = "\"" + String(k) + "\":";
    int i = s.indexOf(pat); if (i < 0) return NAN;
    i += pat.length(); while (i < (int)s.length() && s[i] == ' ') i++;
    return atof(s.substring(i, i + 20).c_str());
  };
  String sender = jStr("sender");
  uint32_t fromNum = (uint32_t)jNum("from");
  if (sender.length() == 0 && fromNum > 0) {
    char idB[SZ_16]; snprintf(idB, sizeof(idB), "!%08x", fromNum); sender = String(idB);
  }
  if (sender.length() < 2 || sender == getOwnNodeId()) return;
  String pType = jStr("type");
  String shortTag = sender.substring(sender.length() > 4 ? sender.length() - 4 : 0);
  if (pType == "nodeinfo") {
    String sn = jStr("shortname"), ln = jStr("longname");
    if (sn.length() == 0) sn = shortTag;
    upsertLoraNode(sender, sn, viaLabel, NAN, NAN, NAN, 0, 0.0f, ln);
  } else if (pType == "position") {
    double latI = jNum("latitude_i"), lonI = jNum("longitude_i"), alt = jNum("altitude");
    if (!isnan(latI) && !isnan(lonI) && (latI != 0 || lonI != 0)) {
      double nLat = latI / 10000000.0, nLon = lonI / 10000000.0;
      if (cfg.mqttMaxDistKm > 0) {
        double dLat = (nLat - state.curLat) * 111.32;
        double dLon = (nLon - state.curLon) * 111.32 * cos(state.curLat * 0.0174533);
        if (sqrt(dLat * dLat + dLon * dLon) > (double)cfg.mqttMaxDistKm) return;
      }
      upsertLoraNode(sender, shortTag, viaLabel, NAN, NAN, NAN, 0, 0.0f, "", true);
      for (auto &n : state.loraNodes) if (n.id == sender) { n.lat = nLat; n.lon = nLon; if (!isnan(alt)) n.alt = (int32_t)alt; nodeDbDirty = true; break; }
    }

  } else if (pType == "telemetry") {
    double t = jNum("temperature"), h = jNum("relative_humidity"), p = jNum("barometric_pressure");
    float pMm = isnan(p) ? NAN : (float)(p * 0.750062);
    upsertLoraNode(sender, shortTag, viaLabel, (float)t, (float)h, pMm, 0, 0.0f, "", true);
  } else if (pType == "text") {
    String txt = jStr("text");
    if (txt.length() > 0) {
      upsertLoraNode(sender, shortTag, viaLabel, NAN, NAN, NAN, 0, 0.0f, "", true);
      String sName = shortTag;
      for (const auto &n : state.loraNodes) if (n.id == sender) { sName = (n.aliasName.length() > 0) ? n.aliasName : n.shortName; break; }
      addChatMessage(sName, txt, true, 2, "broadcast", 0);
    }
  }
}

void parseMqttServiceEnvelope(const uint8_t* b, size_t len, const char* viaLabel = "MQTT") {
  if (!cfg.loraChanDownlink) return;
  size_t i = 0; const uint8_t* mp = nullptr; size_t mpLen = 0; String gwId = "";
  while (i < len) {
    uint32_t tag = pbReadVarint(b, len, i); uint32_t f = tag >> 3, w = tag & 7;
    if (w == 2) {
      uint32_t l = pbReadVarint(b, len, i);
      if (i + l <= len) {
        if (f == 1) { mp = &b[i]; mpLen = l; }
        else if (f == 3 && l <= 16) for (size_t k = 0; k < l; k++) gwId += (char)b[i + k];
        i += l;
      } else break;
    } else if (w == 0) pbReadVarint(b, len, i); else break;
  }
  if (!mp || mpLen == 0) return;
  uint32_t fromId = 0, toId = 0xFFFFFFFF, pktId = 0;
  uint8_t hopLim = 0, hopSt = 0;
  const uint8_t* decPtr = nullptr; size_t decLen = 0;
  const uint8_t* encPtr = nullptr; size_t encLen = 0;
  size_t m = 0;
  while (m < mpLen) {
    uint32_t tag = pbReadVarint(mp, mpLen, m); uint32_t f = tag >> 3, w = tag & 7;
    if (w == 5 && m + 4 <= mpLen) {
      uint32_t v; memcpy(&v, &mp[m], 4); m += 4;
      if (f == 1) fromId = v; else if (f == 2) toId = v; else if (f == 6) pktId = v;
    } else if (w == 2) {
      uint32_t l = pbReadVarint(mp, mpLen, m);
      if (m + l <= mpLen) {
        if (f == 4) { decPtr = &mp[m]; decLen = l; }
        else if (f == 5) { encPtr = &mp[m]; encLen = l; }
        m += l;
      } else break;
    } else if (w == 0) {
      uint32_t v = pbReadVarint(mp, mpLen, m);
      if (f == 9) hopLim = (uint8_t)v;
      else if (f == 15) hopSt = (uint8_t)v;
    } else break;
  }
  uint8_t maxAllowedHops = (cfg.loraHopLimit > 0) ? cfg.loraHopLimit : 7;
  uint8_t hopsTaken = (hopSt >= hopLim && hopSt > 0) ? (hopSt - hopLim) : 0;
  if (cfg.mqttMaxDistKm < 0) {
    if (hopSt > 0 && hopsTaken > maxAllowedHops) return;
  } else if (cfg.mqttMaxDistKm > 0) {
    char idChk[16]; snprintf(idChk, sizeof(idChk), "!%08x", fromId);
    for (const auto &n : state.loraNodes) {
      if (n.id == String(idChk) && (fabs(n.lat) > 0.1 || fabs(n.lon) > 0.1)) {
        double dLat = (n.lat - state.curLat) * 111.32;
        double dLon = (n.lon - state.curLon) * 111.32 * cos(state.curLat * 0.0174533);
        if (sqrt(dLat * dLat + dLon * dLon) > (double)cfg.mqttMaxDistKm) return;
        break;
      }
    }
  }

  if (decPtr && decLen > 0) decodeMeshtasticData(fromId, toId, decPtr, decLen, viaLabel, 0, 0.0f);
  else if (encPtr && encLen > 0 && encLen <= 240) {
    uint8_t plain[SZ_256]; size_t pLen = encLen; bool pkOk = false;
    if (toId == getOwnNodeNum() && encLen > 12) {
      char fBuf[SZ_16]; snprintf(fBuf, sizeof(fBuf), "!%08x", fromId);
      for (const auto &n : state.loraNodes) {
        if (n.id == String(fBuf) && n.hasPubKey && cryptMeshtasticPkc(false, pktId, fromId, n.pubKey, encPtr, encLen, plain, pLen)) {
          pkOk = true; break;
        }
      }
    }
    if (!pkOk) { cryptMeshtasticPayload(pktId, fromId, encPtr, plain, encLen); pLen = encLen; }
    decodeMeshtasticData(fromId, toId, plain, pLen, viaLabel, 0, 0.0f);
  }
  if (hopSt > 0) {
    char idHp[16]; snprintf(idHp, sizeof(idHp), "!%08x", fromId);
    for (auto &n : state.loraNodes) if (n.id == String(idHp)) { n.hopsAway = (int8_t)hopsTaken; break; }
  }

}

void serviceSingleExtraMqtt(bool en, const char* srv, uint16_t prt, const char* usr, const char* pas, const char* top,
                            WiFiClient &cli, bool &stConn, unsigned long &lastTry, unsigned long &lastPing, const char* tag, bool allowPrx = true) {
  if (!en || WiFi.status() != WL_CONNECTED || strlen(srv) == 0) { if (cli.connected()) cli.stop(); stConn = false; return; }
  if (!cli.connected()) {
    stConn = false;
    if (lastTry > 0 && (millis() - lastTry < 60000UL)) return;
    bool logFail = (lastTry == 0);
    lastTry = millis();
    uint16_t usePort = prt ? prt : 1883;
    String viaP = (allowPrx && cfg.proxyType > 0 && strlen(cfg.proxyHost) > 0) ? (" через Proxy " + String(cfg.proxyHost)) : " (Прямой)";
    if (!connectViaProxy(cli, srv, usePort, 2000, allowPrx)) {
      if (logFail) addSysLog(tag, "Ошибка подключения к " + String(srv) + ":" + String(usePort) + viaP);
      return;
    }

    uint8_t pkt[SZ_256]; int pos = 0;
    pkt[pos++] = 0x10; pkt[pos++] = 0; pkt[pos++] = 0x00; pkt[pos++] = 0x04;
    pkt[pos++] = 'M'; pkt[pos++] = 'Q'; pkt[pos++] = 'T'; pkt[pos++] = 'T'; pkt[pos++] = 0x04;
    bool hasAuth = (strlen(usr) > 0);
    pkt[pos++] = hasAuth ? 0xC2 : 0x02; pkt[pos++] = 0x00; pkt[pos++] = 0x3C;
    String cid = "Mesh_" + getOwnNodeId().substring(1) + "_" + String(tag);
    mqttWriteUtf8(pkt, pos, cid.c_str());
    if (hasAuth) { mqttWriteUtf8(pkt, pos, usr); mqttWriteUtf8(pkt, pos, pas); }
  pkt[IDX_1] = pos - 2; cli.write(pkt, pos);
  unsigned long tAck = millis();
  while (millis() - tAck < 1000UL && cli.available() < 4) delay(10);
  if (cli.available() >= 4) {
    uint8_t ack[SZ_16]; cli.read(ack, 4);
    if (ack[IDX_0] == 0x20 && ack[IDX_3] == 0x00) {
        stConn = true; lastPing = millis();
        uint8_t sub[SZ_256]; int sPos = 0; sub[sPos++] = 0x82; sub[sPos++] = 0; sub[sPos++] = 0x00; sub[sPos++] = 0x01;
        String subTop = String(top); subTop.trim();
        int s1 = subTop.indexOf('/'), s2 = (s1 > 0) ? subTop.indexOf('/', s1 + 1) : -1;
        if (cfg.mqttMaxDistKm >= 0 && subTop.startsWith("msh/") && s2 > s1) subTop = subTop.substring(0, s2 + 1) + "#";
        else if (!subTop.endsWith("#")) { if (!subTop.endsWith("/")) subTop += "/"; subTop += "#"; }
        mqttWriteUtf8(sub, sPos, subTop.c_str()); sub[sPos++] = 0x00; sub[IDX_1] = sPos - 2;
        cli.write(sub, sPos);
        addSysLog(tag, "Подключено к " + String(srv));
        return;
      }
    }
    cli.stop(); return;
  }
  stConn = true;
  if (millis() - lastPing >= 25000UL) { lastPing = millis(); uint8_t ping[IDX_2] = { 0xC0, 0x00 }; cli.write(ping, 2); }
  while (cli.available() >= 2) {
    uint8_t hdr = cli.read();
    uint32_t mult = 1, remLen = 0; uint8_t dig = 0;
    do { if (!cli.available()) return; dig = cli.read(); remLen += (dig & 127) * mult; mult *= 128; } while ((dig & 128) != 0);
    if (remLen > 4000) { while (remLen-- > 0 && cli.available()) cli.read(); continue; }
    static uint8_t buf[4096]; uint32_t readCnt = 0; unsigned long t0 = millis();
    while (readCnt < remLen && (millis() - t0 < 250)) if (cli.available()) buf[readCnt++] = cli.read();
    if ((hdr & 0xF0) == 0x30 && readCnt > 4) {
      uint16_t tLen = (buf[IDX_0] << 8) | buf[IDX_1];
      if (2 + tLen < (int)readCnt) {
        const uint8_t* pay = &buf[2 + tLen]; size_t paySz = readCnt - (2 + tLen);
        if (pay[IDX_0] == '{') parseMqttJsonPacket((const char*)pay, paySz, tag);
        else parseMqttServiceEnvelope(pay, paySz, tag);
      }

    }
  }
}

void flushDtnSpoolStep() {
  return;
  bool c1 = cfg.mqttEnabled && cfg.mqttBridgeLora && state.mqttConnected && mqttNetClient.connected();
  bool c2 = cfg.mqtt2Enabled && cfg.mqtt2BridgeLora && state.mqtt2Connected && mqttNetClient2.connected();
  bool c3 = (cfg.mqtt3Mode == 1) && cfg.mqtt3BridgeLora && state.mqtt3Connected && mqttNetClient3.connected();
  if (!c1 && !c2 && !c3) return;
  fs::FS* fs = getDtnFs();
  if (!fs) return;
  String fp = getDtnDayDir(0) + "/lora.jsonl";
  if (!fs->exists(fp)) return;
  File f = fs->open(fp, FILE_READ);
  if (!f) return;
  std::vector<String> lines; bool changed = false;
  while (f.available()) {
    String ln = f.readStringUntil('\n'); ln.trim();
    if (ln.length() < 10) continue;
    bool need1 = c1 && (ln.indexOf("\"s1\":0") > 0);
    bool need2 = c2 && (ln.indexOf("\"s2\":0") > 0);
    bool need3 = c3 && (ln.indexOf("\"s3\":0") > 0);
    if (!changed && (need1 || need2 || need3)) {
      int bi = ln.indexOf("\"b64\":\"");
      if (bi > 0) {
        bi += 7; int be = ln.indexOf("\"", bi);
        String b64 = (be > bi) ? ln.substring(bi, be) : "";
        if (b64.length() > 8) {
          uint8_t raw[SZ_256]; size_t rLen = 0;
          if (mbedtls_base64_decode(raw, sizeof(raw), &rLen, (const uint8_t*)b64.c_str(), b64.length()) == 0 && rLen > 0) {
            String chName = (strlen(cfg.loraChanName) > 0) ? String(cfg.loraChanName) : String("LongFast");
            String subT = "2/e/" + chName + "/" + getOwnNodeId();
            if (need1 && mqttPublishRawTo(mqttNetClient, cfg.mqttTopic, subT, raw, rLen)) { ln.replace("\"s1\":0", "\"s1\":1"); changed = true; }
            if (need2 && mqttPublishRawTo(mqttNetClient2, cfg.mqtt2Topic, subT, raw, rLen)) { ln.replace("\"s2\":0", "\"s2\":1"); changed = true; }
            if (need3 && mqttPublishRawTo(mqttNetClient3, cfg.mqtt3Topic, subT, raw, rLen)) { ln.replace("\"s3\":0", "\"s3\":1"); changed = true; }
          }
        }
      }
    }
    lines.push_back(ln);
  }
  f.close();
  if (changed) {
    File fw = fs->open(fp, FILE_WRITE);
    if (fw) { for (const auto &l : lines) fw.println(l); fw.close(); }
    refreshDtnPendingCounters();
  }
}
void wakeDisconnectedMqtt() {
  if (!mqttNetClient.connected()) lastMqttAttemptMs = 0;
  if (!mqttNetClient2.connected()) lastMqtt2AttemptMs = 0;
  if (!mqttNetClient3.connected()) lastMqtt3AttemptMs = 0;
}

void handleMqttLoop() {
  handleLocalMqttBroker();
  bool prx2 = cfg.mqttCh[1].useProxy || ((cfg.proxyRouteMask & 0x02) != 0);
  bool prx3 = cfg.mqttCh[2].useProxy || ((cfg.proxyRouteMask & 0x04) != 0);
  serviceSingleExtraMqtt(cfg.mqtt2Enabled, cfg.mqtt2Server, cfg.mqtt2Port, cfg.mqtt2User, cfg.mqtt2Pass, cfg.mqtt2Topic,
                         mqttNetClient2, state.mqtt2Connected, lastMqtt2AttemptMs, lastMqtt2PingMs, "MQTT2", prx2);
  serviceSingleExtraMqtt(cfg.mqtt3Mode == 1, cfg.mqtt3Server, cfg.mqtt3Port, cfg.mqtt3User, cfg.mqtt3Pass, cfg.mqtt3Topic,
                         mqttNetClient3, state.mqtt3Connected, lastMqtt3AttemptMs, lastMqtt3PingMs, "MQTT3", prx3);
  static unsigned long lastMqttExTry[3] = {0, 0, 0}, lastMqttExPing[3] = {0, 0, 0};
  const char* exTags[3] = {"MQTT4", "MQTT5", "MQTT6"};
  for (int m = 3; m < 6; m++) {
    bool prxM = cfg.mqttCh[m].useProxy || ((cfg.proxyRouteMask & (1 << m)) != 0);
    serviceSingleExtraMqtt(cfg.mqttCh[m].enabled, cfg.mqttCh[m].server, cfg.mqttCh[m].port, cfg.mqttCh[m].user, cfg.mqttCh[m].pass, cfg.mqttCh[m].topic,
                           mqttNetEx[m - 3], state.mqttExtraConn[m], lastMqttExTry[m - 3], lastMqttExPing[m - 3], exTags[m - 3], prxM);
  }
  if (cfg.mqtt3Mode == 2) state.mqtt3Connected = localMqttSrvStarted;
  flushDtnSpoolStep();
  if (!cfg.mqttEnabled || WiFi.status() != WL_CONNECTED) { if (mqttNetClient.connected()) mqttNetClient.stop(); state.mqttConnected = false; return; }
  if (!mqttNetClient.connected()) { state.mqttConnected = false; connectMqttBroker(); return; }
  state.mqttConnected = true; state.hasInternet = true;
  if (millis() - lastMqttPingMs >= 25000UL) {
    lastMqttPingMs = millis(); uint8_t ping[IDX_2] = { 0xC0, 0x00 }; mqttNetClient.write(ping, 2);
  }
  while (mqttNetClient.available() >= 2) {
    uint8_t hdr = mqttNetClient.read();
    uint32_t mult = 1, remLen = 0; uint8_t dig = 0;
    do { if (!mqttNetClient.available()) return; dig = mqttNetClient.read(); remLen += (dig & 127) * mult; mult *= 128; } while ((dig & 128) != 0);
    if (remLen > 4000) { while (remLen-- > 0 && mqttNetClient.available()) mqttNetClient.read(); continue; }
    static uint8_t buf[4096]; uint32_t readCnt = 0; unsigned long t0 = millis();
    while (readCnt < remLen && (millis() - t0 < 250)) if (mqttNetClient.available()) buf[readCnt++] = mqttNetClient.read();
    buf[readCnt] = 0;
    if ((hdr & 0xF0) == 0x30 && readCnt > 4) {
      uint16_t tLen = (buf[IDX_0] << 8) | buf[IDX_1];
      if (2 + tLen < (int)readCnt) {
        const uint8_t* pay = &buf[2 + tLen]; size_t paySz = readCnt - (2 + tLen);
        if (pay[IDX_0] == '{') parseMqttJsonPacket((const char*)pay, paySz, "MQTT");
        else parseMqttServiceEnvelope(pay, paySz, "MQTT");
      }

    }
  }
}

void pushLoraLog(std::vector<String> &vec, const String &entry) {
  vec.push_back("[" + getNowTimeHM() + "] " + entry); if (vec.size() > 15) vec.erase(vec.begin());
}
static float dRealFreq = 869.075f, dBw = 250.0f;
static uint8_t dSf = 11, dCr = 5;

String getLoraDiagLine() {
  auto lv = [](uint8_t p) -> String { return (p > 0 && p != 255) ? (digitalRead(p) ? "HIGH" : "LOW") : "OFF"; };
  uint8_t r8b5 = (loraHal != nullptr) ? loraHal->SPIreadRegister(0x08B5) : 0;
  char rb[8]; snprintf(rb, sizeof(rb), "0x%02X", r8b5);
  String s = "   (DIAG: Frq=" + String(cfg.loraFreq, 3) + " Off=" + String(cfg.loraFreqOffset, 1) + " Real=" + String(dRealFreq, 4);
  s += " Slot=" + String(cfg.loraChanNum) + " Hop=" + String(cfg.loraHopLimit) + " Pre=" + String(cfg.loraModemPreset) + " Man=" + String(cfg.loraCustomModem ? 1 : 0);
  s += " BW=" + String(dBw, 0) + " SF=" + String(dSf) + " CR=4/" + String(dCr) + " TX=" + String(cfg.loraTxPower) + "dBm TCXO=" + String(cfg.loraTcxo);
  s += (cfg.loraUseLdo ? " LDO" : " DCDC") + String(" RxBst=") + String(cfg.loraRxBoost ? 1 : 0) + " LDRO=" + String(cfg.loraLdro);
  s += " | SPI[" + String(cfg.loraCsPin) + "," + String(cfg.loraDio1Pin) + "," + String(cfg.loraRstPin) + "," + String(cfg.loraBusyPin) + "," + String(cfg.loraSckPin) + "," + String(cfg.loraMisoPin) + "," + String(cfg.loraMosiPin) + "]";
  s += " | FEM[" + String(cfg.loraFemPwrPin) + "," + String(cfg.loraFemCsdPin) + "," + String(cfg.loraFemRxPin) + "," + String(cfg.loraFemTxPin) + ",VEXT=" + String(cfg.loraVextPin) + "]";
  s += " | GPIO[PWR=" + lv(cfg.loraFemPwrPin) + " CSD=" + lv(cfg.loraFemCsdPin) + " RX5=" + lv(cfg.loraFemRxPin) + " TX=" + lv(cfg.loraFemTxPin) + " VEXT=" + lv(cfg.loraVextPin) + "] R08B5=" + String(rb) + ")";
  return s;
}

String getLoraConstLine(float realFreq, float bw, uint8_t sf, uint8_t cr) {
  String s = "(CFG: Frq=" + String(cfg.loraFreq, 3) + " Off=" + String(cfg.loraFreqOffset, 1) + " Real=" + String(realFreq, 4);
  s += " Slot=" + String(cfg.loraChanNum) + " Hop=" + String(cfg.loraHopLimit) + " Pre=" + String(cfg.loraModemPreset) + " Man=" + String(cfg.loraCustomModem ? 1 : 0);
  s += " BW=" + String(bw, 0) + " SF=" + String(sf) + " CR=4/" + String(cr) + " TX=" + String(cfg.loraTxPower) + "dBm TCXO=" + String(cfg.loraTcxo);
  s += (cfg.loraUseLdo ? " LDO" : " DCDC") + String(" RxBst=") + String(cfg.loraRxBoost ? 1 : 0) + " LDRO=" + String(cfg.loraLdro);
  s += " | SPI[" + String(cfg.loraCsPin) + "," + String(cfg.loraDio1Pin) + "," + String(cfg.loraRstPin) + "," + String(cfg.loraBusyPin) + "," + String(cfg.loraSckPin) + "," + String(cfg.loraMisoPin) + "," + String(cfg.loraMosiPin) + "]";
  s += " | FEM[" + String(cfg.loraFemPwrPin) + "," + String(cfg.loraFemCsdPin) + "," + String(cfg.loraFemRxPin) + "," + String(cfg.loraFemTxPin) + ",VEXT=" + String(cfg.loraVextPin) + "])";
  return s;
}

static bool curRxBoostOn = false;

String getLoraDynLine(uint16_t irq) {
  auto lv = [](uint8_t p) -> String { return (p > 0 && p != 255) ? (digitalRead(p) ? "HIGH" : "LOW") : "OFF"; };
  uint8_t r8b5 = (loraHal != nullptr) ? loraHal->SPIreadRegister(0x08B5) : 0;
  char rb[28]; snprintf(rb, sizeof(rb), "R08B5=0x%02X IRQ=0x%04X", r8b5, irq);
  return "(DIAG: RxBst=" + String(curRxBoostOn ? 1 : 0) + " GPIO[PWR=" + lv(cfg.loraFemPwrPin) + " CSD=" + lv(cfg.loraFemCsdPin) + " RX5=" + lv(cfg.loraFemRxPin) + " TX=" + lv(cfg.loraFemTxPin) + " VEXT=" + lv(cfg.loraVextPin) + "] " + String(rb) + ")";
}

bool initLoraModule() {
  ensureMeshPkiKeys(false);
  SPISettings slowSpi(2000000, MSBFIRST, SPI_MODE0);
  const float tcxoVolts[5] = { 0.0f, 1.8f, 2.4f, 3.0f, 3.3f };
  if (cfg.lora1ChipType == 0 || cfg.loraCsPin == 0 || cfg.loraSckPin == 0) cfg.loraEnabled = false;
  if (cfg.lora2ChipType == 0 || cfg.lora2CsPin == 0) cfg.lora2Enabled = false;
  if (!cfg.loraEnabled && !cfg.lora2Enabled) { loraReady = false; lora2Ready = false; state.loraDebug = "OFF"; state.lora2Debug = "OFF"; return false; }
  if (cfg.loraEnabled) {
  if (cfg.loraVextPin > 0 && cfg.loraVextPin != 255) { pinMode(cfg.loraVextPin, OUTPUT); digitalWrite(cfg.loraVextPin, LOW); delay(15); }
  if (cfg.loraFemPwrPin > 0 && cfg.loraFemPwrPin != 255) { pinMode(cfg.loraFemPwrPin, OUTPUT); digitalWrite(cfg.loraFemPwrPin, HIGH); }
  if (cfg.loraFemCsdPin > 0 && cfg.loraFemCsdPin != 255) { pinMode(cfg.loraFemCsdPin, OUTPUT); digitalWrite(cfg.loraFemCsdPin, HIGH); }
  bool hasRxPin = (cfg.loraFemRxPin > 0 && cfg.loraFemRxPin != 255);
  bool twoPinFem = hasRxPin && (cfg.loraFemTxPin > 0 && cfg.loraFemTxPin != 255);
  if (hasRxPin && !twoPinFem) { pinMode(cfg.loraFemRxPin, OUTPUT); digitalWrite(cfg.loraFemRxPin, LOW); }
  pinMode(cfg.loraDio1Pin, INPUT);
  loraSpi.begin(cfg.loraSckPin, cfg.loraMisoPin, cfg.loraMosiPin, cfg.loraCsPin);
  loraHal = new Module(cfg.loraCsPin, cfg.loraDio1Pin, cfg.loraRstPin, cfg.loraBusyPin, loraSpi, slowSpi);
  radio = new MeshSX1262(loraHal);
  if (twoPinFem) {
    static uint32_t rfPins[Module::RFSWITCH_MAX_PINS] = { RADIOLIB_NC, RADIOLIB_NC, RADIOLIB_NC, RADIOLIB_NC, RADIOLIB_NC };
    rfPins[0] = cfg.loraFemRxPin; rfPins[1] = cfg.loraFemTxPin;
    static const Module::RfSwitchMode_t rfTable[] = {
      { Module::MODE_IDLE, { LOW, LOW } }, { Module::MODE_RX, { LOW, LOW } }, { Module::MODE_TX, { HIGH, HIGH } }, END_OF_MODE_TABLE
    };
    radio->setRfSwitchTable(rfPins, rfTable);
  }
  float bw = 250.0f; uint8_t sf = 11, cr = 5;
  if (cfg.loraCustomModem) { bw = cfg.loraBw; sf = cfg.loraSf; cr = cfg.loraCr; }
  else {
    switch (cfg.loraModemPreset) {
      case 0: bw = 250.0f; sf = 11; cr = 5; break; case 1: bw = 125.0f; sf = 12; cr = 8; break;
      case 2: bw = 125.0f; sf = 11; cr = 8; break; case 3: bw = 250.0f; sf = 9;  cr = 5; break;
      case 4: bw = 250.0f; sf = 7;  cr = 5; break; case 5: bw = 125.0f; sf = 10; cr = 5; break;
      case 6: bw = 250.0f; sf = 8;  cr = 5; break; case 7: bw = 500.0f; sf = 7;  cr = 5; break;
    }
  }
  uint8_t tIdx = (cfg.loraTcxo < 5) ? cfg.loraTcxo : 1;
  float slotMHz = (cfg.loraChanNum > 0) ? ((cfg.loraChanNum - 1) * (bw / 1000.0f)) : 0.0f;
  float realFreq = cfg.loraFreq + slotMHz + (cfg.loraFreqOffset / 1000.0f);
  int st = radio->begin(realFreq, bw, sf, cr, 0x2B, cfg.loraTxPower, 16, tcxoVolts[tIdx], cfg.loraUseLdo);
  if (st == RADIOLIB_ERR_NONE) {
    radio->setPreambleLength(16);
    if (cfg.loraUseLdo) radio->setRegulatorLDO();
    radio->setCurrentLimit(140.0);
    radio->setCRC(2);
    radio->setDio2AsRfSwitch(true);
    if (cfg.loraLdro == 1) radio->forceLDRO(false); else if (cfg.loraLdro == 2) radio->forceLDRO(true);
    curRxBoostOn = (cfg.loraRxBoost != 0);
    radio->setRxBoostedGainMode(curRxBoostOn);
    radio->setDio1Action(onLoraDio1Rise); radio->startReceive();
    loraReady = true; state.loraDebug = String(getLora1ChipName()) + " OK (" + String(realFreq, 3) + " MHz)";
  }
 else {
    loraReady = false; state.loraDebug = String(getLora1ChipName()) + " ERR: " + String(st);
  }

  addSysLog("LORA", "Init st=" + String(st) + " Freq=" + String(realFreq, 4) + (cfg.loraUseLdo ? " LDO" : " DCDC") + "\n" + getLoraConstLine(realFreq, bw, sf, cr));
  }
  if (cfg.lora2Enabled && cfg.lora2CsPin > 0 && cfg.lora2CsPin != 255) {
    if (cfg.lora2FemPwrPin > 0 && cfg.lora2FemPwrPin != 255) { pinMode(cfg.lora2FemPwrPin, OUTPUT); digitalWrite(cfg.lora2FemPwrPin, HIGH); }
    if (cfg.lora2FemCsdPin > 0 && cfg.lora2FemCsdPin != 255) { pinMode(cfg.lora2FemCsdPin, OUTPUT); digitalWrite(cfg.lora2FemCsdPin, HIGH); }
    bool hasRx2 = (cfg.lora2FemRxPin > 0 && cfg.lora2FemRxPin != 255);
    bool twoPin2 = hasRx2 && (cfg.lora2FemTxPin > 0 && cfg.lora2FemTxPin != 255);
    if (hasRx2 && !twoPin2) { pinMode(cfg.lora2FemRxPin, OUTPUT); digitalWrite(cfg.lora2FemRxPin, LOW); }
    pinMode(cfg.lora2Dio1Pin, INPUT);
    bool shareSpi = (cfg.lora2SckPin == 0 || cfg.lora2SckPin == cfg.loraSckPin);
    SPIClass* s2Ptr = shareSpi ? &loraSpi : &loraSpi2;
    if (!shareSpi) loraSpi2.begin(cfg.lora2SckPin, cfg.lora2MisoPin, cfg.lora2MosiPin, cfg.lora2CsPin);
    loraHal2 = new Module(cfg.lora2CsPin, cfg.lora2Dio1Pin, cfg.lora2RstPin, cfg.lora2BusyPin, *s2Ptr, slowSpi);
    float bw2 = 250.0f; uint8_t sf2 = 11, cr2 = 5;
    if (cfg.lora2CustomModem) { bw2 = cfg.lora2Bw; sf2 = cfg.lora2Sf; cr2 = cfg.lora2Cr; }
    else {
      switch (cfg.lora2ModemPreset) {
        case 0: bw2 = 250.0f; sf2 = 11; cr2 = 5; break; case 1: bw2 = 125.0f; sf2 = 12; cr2 = 8; break;
        case 2: bw2 = 125.0f; sf2 = 11; cr2 = 8; break; case 3: bw2 = 250.0f; sf2 = 9;  cr2 = 5; break;
        case 4: bw2 = 250.0f; sf2 = 7;  cr2 = 5; break; case 5: bw2 = 125.0f; sf2 = 10; cr2 = 5; break;
        case 6: bw2 = 250.0f; sf2 = 8;  cr2 = 5; break; case 7: bw2 = 500.0f; sf2 = 7;  cr2 = 5; break;
      }
    }
    float slot2 = (cfg.lora2ChanNum > 0) ? ((cfg.lora2ChanNum - 1) * (bw2 / 1000.0f)) : 0.0f;
    float f2 = cfg.lora2Freq + slot2 + (cfg.lora2FreqOffset / 1000.0f);
    int st2 = -1;
    if (cfg.lora2ChipType == 3) {
      SX1278* r78 = new SX1278(loraHal2);
      st2 = r78->begin(f2, bw2, sf2, cr2, 0x2B, cfg.lora2TxPower, 16);
      if (st2 == RADIOLIB_ERR_NONE) { r78->setCRC(true); r78->setDio0Action(onLora2Dio1Rise, RISING); r78->startReceive(); }
      radio2 = r78;
    } else {
      MeshSX1262* r62 = new MeshSX1262(loraHal2);
      if (twoPin2) {
        static uint32_t rfPins2[Module::RFSWITCH_MAX_PINS] = { RADIOLIB_NC, RADIOLIB_NC, RADIOLIB_NC, RADIOLIB_NC, RADIOLIB_NC };
        rfPins2[0] = cfg.lora2FemRxPin; rfPins2[1] = cfg.lora2FemTxPin;
        static const Module::RfSwitchMode_t rfTable2[] = {
          { Module::MODE_IDLE, { LOW, LOW } }, { Module::MODE_RX, { LOW, LOW } }, { Module::MODE_TX, { HIGH, HIGH } }, END_OF_MODE_TABLE
        };
        r62->setRfSwitchTable(rfPins2, rfTable2);
      }
      st2 = r62->begin(f2, bw2, sf2, cr2, 0x2B, cfg.lora2TxPower, 16, tcxoVolts[(cfg.lora2Tcxo < 5) ? cfg.lora2Tcxo : 1], cfg.lora2UseLdo);
      if (st2 == RADIOLIB_ERR_NONE) {
        r62->calibrateImage(f2); r62->setCRC(true); r62->setPreambleLength(16);
        r62->setCurrentLimit(140.0); r62->setDio2AsRfSwitch(true);
        r62->setRxBoostedGainMode(cfg.lora2RxBoost == 1);
        r62->setDio1Action(onLora2Dio1Rise); r62->startReceive();
      }
      radio2 = r62;
    }
    if (st2 == RADIOLIB_ERR_NONE) {
      lora2Ready = true; state.lora2Debug = String(getLora2ChipName()) + " OK (" + String(f2, 3) + " MHz)";
    } else {
      lora2Ready = false; state.lora2Debug = String(getLora2ChipName()) + " ERR: " + String(st2);
    }
    addSysLog("LORA2", "Init st=" + String(st2) + " Chip=" + String(getLora2ChipName()) + " Freq=" + String(f2, 4));
  } else {
    lora2Ready = false; state.lora2Debug = "OFF";
  }
  return loraReady || lora2Ready;
}

void sendLora2RawBytes(uint8_t* data, size_t len) {
  if (!lora2Ready || !cfg.lora2Enabled || !cfg.lora2TxEnabled || radio2 == nullptr) return;
  bool onePin2 = (cfg.lora2FemRxPin > 0 && cfg.lora2FemRxPin != 255) && (cfg.lora2FemTxPin == 0 || cfg.lora2FemTxPin == 255);
  if (onePin2) digitalWrite(cfg.lora2FemRxPin, HIGH);
  radio2->standby();
  if (radio2->transmit(data, len) == RADIOLIB_ERR_NONE) {
    state.lora2TxCount++; state.ledLoraFlashUntil = millis() + 50UL; state.ledLoraTxFlashUntil = millis() + 90UL;
  }
  if (onePin2) digitalWrite(cfg.lora2FemRxPin, LOW);
  radio2->startReceive(); lora2RxFlag = false;
}

void sendLoraRawBytes(uint8_t* data, size_t len) {
  if (loraReady && cfg.loraEnabled && cfg.loraTxEnabled) {
    bool onePinCtx = (cfg.loraFemRxPin > 0 && cfg.loraFemRxPin != 255) && (cfg.loraFemTxPin == 0 || cfg.loraFemTxPin == 255);
    if (onePinCtx) digitalWrite(cfg.loraFemRxPin, HIGH);
    radio->standby();
    if (radio->transmit(data, len) == RADIOLIB_ERR_NONE) {
      state.loraTxCount++; state.ledLoraFlashUntil = millis() + 50UL; state.ledLoraTxFlashUntil = millis() + 90UL;
      uint32_t toNode = 0; if (len >= 4) memcpy(&toNode, data, 4);
      char b[SZ_64]; snprintf(b, sizeof(b), "TX %dB -> %s", (int)len, (toNode == 0xFFFFFFFF) ? "ALL" : String(toNode, HEX).c_str());
      pushLoraLog(state.loraTxLog, String(b));
    }
    if (onePinCtx) digitalWrite(cfg.loraFemRxPin, LOW);
    radio->startReceive(); loraRxFlag = false;
  }
  if (lora2Ready && cfg.lora2Enabled && cfg.lora2TxEnabled) sendLora2RawBytes(data, len);
}

void publishMqttServiceEnvelope(uint32_t toNode, uint32_t pktId, const uint8_t* encData, size_t encLen, const String &txtNote = "") {
  uint32_t fromId = getOwnNodeNum(); String ownId = getOwnNodeId();
  String chName = (strlen(cfg.loraChanName) > 0) ? String(cfg.loraChanName) : String("LongFast");
  uint8_t hop = (cfg.loraHopLimit > 7) ? 3 : cfg.loraHopLimit;
  uint8_t mp[SZ_256]; int m = 0;
  mp[m++] = 0x0D; memcpy(&mp[m], &fromId, 4); m += 4;
  mp[m++] = 0x15; memcpy(&mp[m], &toNode, 4); m += 4;
  mp[m++] = 0x2A; pbWriteVarint(mp, m, encLen); memcpy(&mp[m], encData, encLen); m += encLen;
  mp[m++] = 0x35; memcpy(&mp[m], &pktId, 4); m += 4;
  mp[m++] = 0x48; mp[m++] = hop; mp[m++] = 0x78; mp[m++] = hop;
  mp[m++] = 0x98; mp[m++] = 0x01; mp[m++] = (uint8_t)(fromId & 0xFF);
  uint8_t env[SZ_512]; int e = 0;
  env[e++] = 0x0A; pbWriteVarint(env, e, m); memcpy(&env[e], mp, m); e += m;
  env[e++] = 0x12; env[e++] = chName.length(); memcpy(&env[e], chName.c_str(), chName.length()); e += chName.length();
  env[e++] = 0x1A; env[e++] = ownId.length(); memcpy(&env[e], ownId.c_str(), ownId.length()); e += ownId.length();
  char b64Env[440] = {0}; size_t b64Len = 0;
  mbedtls_base64_encode((uint8_t*)b64Env, sizeof(b64Env), &b64Len, env, e);
  uint8_t d1 = (cfg.mqttEnabled && state.mqttConnected && cfg.loraChanUplink) ? 1 : 0;
  uint8_t d2 = (cfg.mqtt2Enabled && state.mqtt2Connected && cfg.loraChanUplink) ? 1 : 0;
  uint8_t d3 = (cfg.mqtt3Mode > 0 && (state.mqtt3Connected || localMqttSrvStarted) && cfg.loraChanUplink) ? 1 : 0;
  char tStr[16]; snprintf(tStr, sizeof(tStr), "!%08x", toNode);
  uint32_t origTs = (uint32_t)(getActiveLocalTime() - cfg.gmtOffsetSec);
  recordDtnPacket("lora", pktId, origTs, "TX", ownId, (toNode == 0xFFFFFFFF) ? "broadcast" : String(tStr), txtNote, String(b64Env), d1, d2, d3, 1);
  if (!cfg.loraChanUplink) return;
  mqttPublishBytes("2/e/" + chName + "/" + ownId, env, e);
}

static uint32_t seenPktRing[48] = {0};
static uint8_t seenPktPos = 0;
bool isDuplicateMeshPkt(uint32_t pktId) {
  if (pktId == 0) return false;
  for (int i = 0; i < 48; i++) if (seenPktRing[i] == pktId) return true;
  seenPktRing[seenPktPos] = pktId;
  seenPktPos = (seenPktPos + 1) % 48;
  return false;
}

void sendMeshtasticFrame(uint32_t toNode, uint8_t portnum, const uint8_t* payload, size_t pLen, bool wantResp, uint32_t reqId, uint32_t replyId, bool isEmoji) {
  if (pLen > 195) return;
  uint32_t fromId = getOwnNodeNum(), pktId = (uint32_t)esp_random();
  uint8_t key[IDX_16], chHash = 0; getActiveChannelKey(key, chHash);
  uint8_t plain[SZ_256]; int p = 0;
  plain[p++] = 0x08; pbWriteVarint(plain, p, portnum);
  if (payload != nullptr && pLen > 0) {
    plain[p++] = 0x12; pbWriteVarint(plain, p, pLen); memcpy(&plain[p], payload, pLen); p += pLen;
  }
  if (wantResp) { plain[p++] = 0x18; plain[p++] = 0x01; }
  if (reqId > 0) { plain[p++] = 0x35; memcpy(&plain[p], &reqId, 4); p += 4; }
  if (replyId > 0) { plain[p++] = 0x3D; memcpy(&plain[p], &replyId, 4); p += 4; }
  if (isEmoji) { plain[p++] = 0x40; plain[p++] = 0x01; }
  if (cfg.loraOkToMqtt) { plain[p++] = 0x48; plain[p++] = 0x01; }
  uint8_t hop = (cfg.loraHopLimit > 7) ? 3 : cfg.loraHopLimit;
  uint8_t frame[SZ_256]; memset(frame, 0, sizeof(frame));
  memcpy(&frame[IDX_0], &toNode, 4); memcpy(&frame[IDX_4], &fromId, 4); memcpy(&frame[IDX_8], &pktId, 4);
  bool isSysReq = (portnum != 1);
  frame[IDX_12] = (hop & 0x07) | ((!isSysReq && toNode != 0xFFFFFFFF) ? 0x08 : 0x00) | ((hop & 0x07) << 5);
  frame[IDX_12 + 1] = chHash;
  frame[IDX_12 + 3] = (toNode == 0xFFFFFFFF) ? 0x00 : (uint8_t)(toNode & 0xFF);
  size_t encLen = p; bool usedPkc = false;
  if (toNode != 0xFFFFFFFF && !isSysReq) {
    char tBuf[SZ_16]; snprintf(tBuf, sizeof(tBuf), "!%08x", toNode);
    for (const auto &n : state.loraNodes) {
      if (n.id == String(tBuf) && n.hasPubKey && cryptMeshtasticPkc(true, pktId, fromId, n.pubKey, plain, p, &frame[IDX_16], encLen)) {
        frame[IDX_12 + 1] = 0x00; usedPkc = true; break;
      }
    }
    if (!usedPkc && !cfg.loraAllowLegacyDm) return;
  }
  if (!usedPkc) cryptMeshtasticPayload(pktId, fromId, plain, &frame[IDX_16], p);
  if (loraReady && cfg.loraEnabled && cfg.loraTxEnabled) sendLoraRawBytes(frame, IDX_16 + encLen);
  String tNote = ((portnum == 1 || portnum == 66) && payload && pLen > 0) ? String((const char*)payload, min((size_t)120, pLen)) : ("[Port " + String(portnum) + "]");
  if (wantResp || (cfg.mqttEnabled && cfg.mqttBridgeLora) || (cfg.mqtt2Enabled && cfg.mqtt2BridgeLora) || (cfg.mqtt3Mode > 0 && cfg.mqtt3BridgeLora)) {
    publishMqttServiceEnvelope(toNode, pktId, &frame[IDX_16], encLen, tNote);
  }

}

void sendMeshtasticNodeInfo(bool wantResp, uint32_t toNode = 0xFFFFFFFF, uint32_t reqId = 0) {
  ensureMeshPkiKeys(false);
  String ownId = getOwnNodeId(), sName = String(cfg.nodeShortName), lName = String(cfg.nodeLongName);
  if (lName.length() == 0 || lName.startsWith("Hub ")) lName = "Meshtastic " + sName;
  uint8_t u[SZ_128]; int p = 0;
  u[p++] = 0x0A; u[p++] = ownId.length(); memcpy(&u[p], ownId.c_str(), ownId.length()); p += ownId.length();
  u[p++] = 0x12; u[p++] = lName.length(); memcpy(&u[p], lName.c_str(), lName.length()); p += lName.length();
  u[p++] = 0x1A; u[p++] = sName.length(); memcpy(&u[p], sName.c_str(), sName.length()); p += sName.length();
  uint64_t mac = ESP.getEfuseMac(); u[p++] = 0x22; u[p++] = 6;
  for (int i = 0; i < 6; i++) u[p++] = (mac >> (i * 8)) & 0xFF;
  uint8_t hwModel = 39;
#if CONFIG_IDF_TARGET_ESP32S3
  if (cfg.loraFemPwrPin > 0 && cfg.loraFemPwrPin != 255) hwModel = 110;
  else if (cfg.loraCsPin == 8 && cfg.loraDio1Pin == 14) hwModel = 43;
#endif
  u[p++] = 0x28; u[p++] = hwModel;
  if (cfg.loraUnlicensed) { u[p++] = 0x30; u[p++] = 0x01; }
  if (cfg.loraRole > 0) { u[p++] = 0x38; pbWriteVarint(u, p, cfg.loraRole); }
  uint8_t pub[SZ_32]; size_t dLen = 0;
  if (mbedtls_base64_decode(pub, SZ_32, &dLen, (const uint8_t*)cfg.loraPubKey, strlen(cfg.loraPubKey)) == 0 && dLen == SZ_32) {
    u[p++] = 0x42; u[p++] = SZ_32; memcpy(&u[p], pub, SZ_32); p += SZ_32;
  }
  sendMeshtasticFrame(toNode, 4, u, p, wantResp, reqId);
  if ((wantResp || cfg.mqttBridgeLora) && cfg.loraChanUplink) {
    String chName = (strlen(cfg.loraChanName) > 0) ? String(cfg.loraChanName) : String("LongFast");
    String j = "{\"from\":" + String(getOwnNodeNum()) + ",\"sender\":\"" + ownId + "\",\"type\":\"nodeinfo\",\"payload\":{\"id\":\"" + ownId + "\",\"longname\":\"" + lName + "\",\"shortname\":\"" + sName + "\"}}";
    mqttPublishJson("2/json/" + chName + "/" + ownId, j);
  }
}

void sendMeshtasticPosition(bool wantResp = false, uint32_t toNode = 0xFFFFFFFF, uint32_t reqId = 0) {
  int32_t latI = (int32_t)(state.curLat * 10000000.0);
  int32_t lonI = (int32_t)(state.curLon * 10000000.0);
  uint32_t altU = (uint32_t)max(0, (int)state.curAlt);
  uint32_t nowUtc = (uint32_t)((getCurrentGpsEpoch() > 0) ? getCurrentGpsEpoch() : getCurrentNetEpoch());
  uint8_t posBuf[SZ_64]; int p = 0;
  posBuf[p++] = 0x0D; memcpy(&posBuf[p], &latI, 4); p += 4;
  posBuf[p++] = 0x15; memcpy(&posBuf[p], &lonI, 4); p += 4;
  if (altU > 0) { posBuf[p++] = 0x18; pbWriteVarint(posBuf, p, altU); }
  if (nowUtc > 0) { posBuf[p++] = 0x25; memcpy(&posBuf[p], &nowUtc, 4); p += 4; }
  posBuf[p++] = 0xB8; posBuf[p++] = 0x01; posBuf[p++] = 32;
  sendMeshtasticFrame(toNode, 3, posBuf, p, wantResp, reqId);
  if ((wantResp || cfg.mqttBridgeLora) && cfg.loraChanUplink) {
    String ownId = getOwnNodeId();
    String chName = (strlen(cfg.loraChanName) > 0) ? String(cfg.loraChanName) : String("LongFast");
    String j = "{\"from\":" + String(getOwnNodeNum()) + ",\"sender\":\"" + ownId + "\",\"type\":\"position\",\"payload\":{\"latitude_i\":" + String(latI) + ",\"longitude_i\":" + String(lonI) + ",\"altitude\":" + String(altU) + "}}";
    mqttPublishJson("2/json/" + chName + "/" + ownId, j);
  }
}

void sendMeshtasticTelemetry(bool isEnv, uint32_t toNode, uint32_t reqId) {
  uint8_t sub[SZ_64]; int s = 0;
  if (isEnv) {
    if (!isnan(state.homeTemp)) { sub[s++] = 0x0D; memcpy(&sub[s], &state.homeTemp, 4); s += 4; }
    if (!isnan(state.homeHum))  { sub[s++] = 0x15; memcpy(&sub[s], &state.homeHum, 4); s += 4; }
    if (!isnan(state.homePress)) { float hpa = state.homePress * 1.33322f; sub[s++] = 0x1D; memcpy(&sub[s], &hpa, 4); s += 4; }
    if (!isnan(state.homeLight)) { sub[s++] = 0x5D; memcpy(&sub[s], &state.homeLight, 4); s += 4; }
    if (!isnan(state.homeWind))  { sub[s++] = 0x65; memcpy(&sub[s], &state.homeWind, 4); s += 4; }
  } else {
    uint32_t bat = (state.batPct >= 0) ? (uint32_t)state.batPct : 101U;
    float v = (state.batVolts > 0.5f) ? state.batVolts : 4.15f;
    float air = (float)state.loraAirUtilPct;
    uint32_t up = millis() / 1000UL;
    sub[s++] = 0x08; pbWriteVarint(sub, s, bat);
    sub[s++] = 0x15; memcpy(&sub[s], &v, 4); s += 4;
    sub[s++] = 0x25; memcpy(&sub[s], &air, 4); s += 4;
    sub[s++] = 0x28; pbWriteVarint(sub, s, up);
  }

  uint8_t tb[SZ_128]; int p = 0;
  uint32_t nowUtc = (uint32_t)((getCurrentGpsEpoch() > 0) ? getCurrentGpsEpoch() : getCurrentNetEpoch());
  if (nowUtc > 0) { tb[p++] = 0x0D; memcpy(&tb[p], &nowUtc, 4); p += 4; }
  tb[p++] = isEnv ? 0x1A : 0x12; pbWriteVarint(tb, p, s); memcpy(&tb[p], sub, s); p += s;
  sendMeshtasticFrame(toNode, 67, tb, p, false, reqId);
}

void relayExternalSensorToLora(LoraNodeData &n) {
  if (!loraReady || !cfg.loraEnabled || !cfg.loraTxEnabled || (n.bridgeMode != 1 && n.bridgeMode != 3)) return;
  uint8_t sub[SZ_64]; int s = 0;
  if (!isnan(n.temp)) { sub[s++] = 0x0D; memcpy(&sub[s], &n.temp, 4); s += 4; }
  if (!isnan(n.hum))  { sub[s++] = 0x15; memcpy(&sub[s], &n.hum, 4); s += 4; }
  if (!isnan(n.press)) { float hpa = n.press * 1.33322f; sub[s++] = 0x1D; memcpy(&sub[s], &hpa, 4); s += 4; }
  if (!isnan(n.light)) { sub[s++] = 0x5D; memcpy(&sub[s], &n.light, 4); s += 4; }
  if (!isnan(n.wind))  { sub[s++] = 0x65; memcpy(&sub[s], &n.wind, 4); s += 4; }
  if (s == 0) return;
  uint8_t tb[SZ_128]; int p = 0;
  uint32_t nowUtc = (uint32_t)((getCurrentGpsEpoch() > 0) ? getCurrentGpsEpoch() : getCurrentNetEpoch());
  if (nowUtc > 0) { tb[p++] = 0x0D; memcpy(&tb[p], &nowUtc, 4); p += 4; }
  tb[p++] = 0x1A; pbWriteVarint(tb, p, s); memcpy(&tb[p], sub, s); p += s;
  sendMeshtasticFrame(0xFFFFFFFF, 67, tb, p, false);
  if (n.aliasName.length() > 0 && (millis() - n.lastRelayTxtMs > 600000UL || n.lastRelayTxtMs == 0)) {
    n.lastRelayTxtMs = millis();
    String msg = n.aliasName + ":";
    if (!isnan(n.temp)) msg += " " + fmtTemp(n.temp);
    if (!isnan(n.hum))  msg += " " + String(n.hum, 0) + "%";
    if (!isnan(n.press)) msg += " " + fmtPress(n.press);
    delay(150);
    sendMeshtasticFrame(0xFFFFFFFF, 1, (const uint8_t*)msg.c_str(), msg.length(), false);
  }
}

void sendNodeLiveQuery(const String &targetId, uint8_t queryType) {
  String hexStr = targetId.startsWith("!") ? targetId.substring(1) : targetId;
  uint32_t toNode = (uint32_t)strtoul(hexStr.c_str(), nullptr, 16);
  if (toNode == 0) return;
  if (queryType == 1) sendMeshtasticNodeInfo(true, toNode);
  else if (queryType == 2) sendMeshtasticPosition(true, toNode);
  else if (queryType == 3) { uint8_t tr[2] = { 0x08, 0x00 }; sendMeshtasticFrame(toNode, 70, tr, 2, true); }
  else if (queryType == 4) { uint8_t e[2] = { 0x1A, 0x00 }; sendMeshtasticFrame(toNode, 67, e, 2, true); }
  else if (queryType == 5) { uint8_t d[2] = { 0x12, 0x00 }; sendMeshtasticFrame(toNode, 67, d, 2, true); }
  else if (queryType == 6) sendMeshtasticFrame(toNode, 71, nullptr, 0, true);
}

void parseIncomingLoraBytes(const uint8_t* buf, size_t len, int rssi, float snr, const String &bandTag = "") {
  String hexStr = ""; size_t dumpLen = (len > 24) ? 24 : len;
  for (size_t k = 0; k < dumpLen; k++) { char hb[SZ_16]; snprintf(hb, sizeof(hb), "%02X ", buf[k]); hexStr += hb; }
  addSysLog("LORA-RX", "len=" + String(len) + " RSSI=" + String(rssi) + " SNR=" + String(snr, 1) + " HEX: " + hexStr);
  if (len <= IDX_16) return;
  uint32_t toNode   = (uint32_t)buf[IDX_0] | ((uint32_t)buf[IDX_1] << 8) | ((uint32_t)buf[IDX_2] << 16) | ((uint32_t)buf[IDX_3] << 24);
  uint32_t fromNode = (uint32_t)buf[IDX_4] | ((uint32_t)buf[IDX_5] << 8) | ((uint32_t)buf[IDX_6] << 16) | ((uint32_t)buf[IDX_7] << 24);
  uint32_t pktId    = (uint32_t)buf[IDX_8] | ((uint32_t)buf[IDX_8 + 1] << 8) | ((uint32_t)buf[IDX_8 + 2] << 16) | ((uint32_t)buf[IDX_8 + 3] << 24);
  uint8_t chHash    = buf[IDX_12 + 1];
  String useVia = (bandTag.length() > 0) ? bandTag : getLora1BandTag();
  if (fromNode != 0 && fromNode != 0xFFFFFFFF && fromNode != getOwnNodeNum()) {
    char rawId[SZ_16]; snprintf(rawId, sizeof(rawId), "!%08x", fromNode);
    upsertLoraNode(String(rawId), String(rawId).substring(5), useVia, NAN, NAN, NAN, rssi, snr, "", true);
  }
  char dbg[SZ_64]; snprintf(dbg, sizeof(dbg), "!%08x ch:0x%02X %dB RSSI:%d", fromNode, chHash, (int)len, rssi);
  pushLoraLog(state.loraRxLog, String(dbg));
  size_t cLen = len - IDX_16; if (cLen > 240) cLen = 240;
  uint8_t plain[SZ_256]; bool decOk = false;
  if (chHash == 0x00 && toNode == getOwnNodeNum()) {
    char fBuf[SZ_16]; snprintf(fBuf, sizeof(fBuf), "!%08x", fromNode);
    for (const auto &n : state.loraNodes) {
      if (n.id == String(fBuf) && n.hasPubKey && cryptMeshtasticPkc(false, pktId, fromNode, n.pubKey, &buf[IDX_16], cLen, plain, cLen)) {
        decOk = true; break;
      }
    }
  }
  if (chHash == 0x00 && toNode == getOwnNodeNum() && !decOk) {
    static unsigned long lastKeyReqMs = 0;
    if (millis() - lastKeyReqMs > 15000UL) { lastKeyReqMs = millis(); sendMeshtasticNodeInfo(true, fromNode); }
    return;
  }
  if (!decOk) cryptMeshtasticPayload(pktId, fromNode, &buf[IDX_16], plain, cLen);
  uint8_t hopLim = buf[IDX_12] & 0x07, hopSt = (buf[IDX_12] >> 5) & 0x07;
  int8_t hops = (hopSt >= hopLim && hopSt > 0) ? (int8_t)(hopSt - hopLim) : ((hopLim > 0 && hopLim <= 7) ? (int8_t)(7 - hopLim) : 0);
  bool wantAck = ((buf[IDX_12] & 0x08) != 0);
  decodeMeshtasticData(fromNode, toNode, plain, cLen, useVia, rssi, snr, pktId, wantAck);
  char fH[SZ_16]; snprintf(fH, sizeof(fH), "!%08x", fromNode);
  for (auto &n : state.loraNodes) if (n.id == String(fH)) { n.hopsAway = hops; break; }
}

static unsigned long scanBoostPhase2Ms = 0;
static unsigned long scanBoostEndMs = 0;
static uint8_t scanBoostStep = 0;
static unsigned long lastStrongRssiMs = 0;

void triggerNodeScan() {
  unsigned long now = millis();
  state.loraScanUntil = now + 55000UL;
  scanBoostStep = 1;
  scanBoostPhase2Ms = now + 30000UL;
  scanBoostEndMs = now + 55000UL;
  if (loraReady && cfg.loraEnabled) {
    curRxBoostOn = true;
    radio->setRxBoostedGainMode(true);
    radio->startReceive();
  }
  addSysLog("SCAN", "Поиск нод: Фаза 1/2 (RX Boost=ВКЛ на 30с)...");
  sendMeshtasticNodeInfo(true, 0xFFFFFFFF);
  delay(120);
  sendMeshtasticPosition(true, 0xFFFFFFFF);
}

void sendLoraTelemetry() {
  sendMeshtasticNodeInfo(false);
  delay(100);
  sendMeshtasticPosition(false);
}

void sendLoraTextMessage(const String &text, const String &targetId = "broadcast", uint32_t replyId = 0, bool isEmoji = false) {
  if (text.length() == 0) return;
  uint32_t toNode = 0xFFFFFFFF;
  if (targetId != "broadcast" && targetId.length() >= 8) {
    String hexStr = targetId.startsWith("!") ? targetId.substring(1) : targetId;
    toNode = (uint32_t)strtoul(hexStr.c_str(), nullptr, 16);
  }
  sendMeshtasticFrame(toNode, 1, (const uint8_t*)text.c_str(), text.length(), false, 0, replyId, isEmoji);
  bool anyJson = cfg.mqttCh[0].jsonEnabled || cfg.mqttCh[1].jsonEnabled || cfg.mqttCh[2].jsonEnabled || cfg.mqttCh[3].jsonEnabled || cfg.mqttCh[4].jsonEnabled || cfg.mqttCh[5].jsonEnabled;
  if (anyJson && cfg.loraChanUplink) {
    String clean = text; clean.replace("\"", "'");
    String ownId = getOwnNodeId();
    String chName = (strlen(cfg.loraChanName) > 0) ? String(cfg.loraChanName) : String("LongFast");
    String jsPayload = "{\"from\":" + String(getOwnNodeNum()) + ",\"sender\":\"" + ownId + "\",\"type\":\"text\",\"payload\":{\"text\":\"" + clean + "\"}}";
    if (cfg.mqttEnabled && state.mqttConnected && cfg.mqttCh[0].jsonEnabled) mqttPublishRawTo(mqttNetClient, cfg.mqttTopic, "2/json/" + chName + "/" + ownId, (const uint8_t*)jsPayload.c_str(), jsPayload.length());
    if (cfg.mqtt2Enabled && state.mqtt2Connected && cfg.mqttCh[1].jsonEnabled) mqttPublishRawTo(mqttNetClient2, cfg.mqtt2Topic, "2/json/" + chName + "/" + ownId, (const uint8_t*)jsPayload.c_str(), jsPayload.length());
    if (cfg.mqtt3Mode == 1 && state.mqtt3Connected && cfg.mqttCh[2].jsonEnabled) mqttPublishRawTo(mqttNetClient3, cfg.mqtt3Topic, "2/json/" + chName + "/" + ownId, (const uint8_t*)jsPayload.c_str(), jsPayload.length());
    for (int m = 3; m < 6; m++) if (cfg.mqttCh[m].enabled && state.mqttExtraConn[m] && cfg.mqttCh[m].jsonEnabled) mqttPublishRawTo(mqttNetEx[m - 3], cfg.mqttCh[m].topic, "2/json/" + chName + "/" + ownId, (const uint8_t*)jsPayload.c_str(), jsPayload.length());
  }

}

void updateLoraMesh() {
  unsigned long nowLoop = millis();
  if (loraReady && cfg.loraEnabled && scanBoostStep > 0) {
    if (scanBoostStep == 1 && nowLoop >= scanBoostPhase2Ms) {
      scanBoostStep = 2;
      curRxBoostOn = false;
      radio->setRxBoostedGainMode(false);
      radio->startReceive();
      addSysLog("SCAN", "Поиск нод: Фаза 2/2 (RX Boost=ВЫКЛ на 25с)...");
      sendMeshtasticNodeInfo(true, 0xFFFFFFFF);
    } else if (scanBoostStep == 2 && nowLoop >= scanBoostEndMs) {
      scanBoostStep = 0;
      curRxBoostOn = (cfg.loraRxBoost != 0);
      radio->setRxBoostedGainMode(curRxBoostOn);
      radio->startReceive();
      addSysLog("SCAN", "Поиск нод завершён -> возврат RX Boost=" + String(cfg.loraRxBoost == 2 ? "АВТО" : (curRxBoostOn ? "ВКЛ" : "ВЫКЛ")));
    }
  } else if (loraReady && cfg.loraEnabled && cfg.loraRxBoost == 2 && !curRxBoostOn && (nowLoop - lastStrongRssiMs >= 10000UL)) {
    curRxBoostOn = true;
    radio->setRxBoostedGainMode(true);
    radio->startReceive();
  }

  if (loraReady && cfg.loraEnabled && (loraRxFlag || (radio->getIrqFlags() & RADIOLIB_SX126X_IRQ_RX_DONE))) {
    loraRxFlag = false;
    uint16_t curIrq = radio->getIrqFlags();
    uint8_t rxBuf[SZ_256];
    int rxState = radio->readData(rxBuf, 0);
    size_t len = radio->getPacketLength();
    if (len == 0) len = radio->getPacketLength(true);
    float fErr = radio->getFrequencyError(), snr = radio->getSNR(); int rssi = (int)radio->getRSSI();
    if (rxState == RADIOLIB_ERR_NONE && len > 16 && len <= 255) {
      state.loraRxCount++; state.ledLoraFlashUntil = millis() + 50UL;
      if (scanBoostStep == 0 && cfg.loraRxBoost == 2) {
        if (rssi > -45) {
          lastStrongRssiMs = nowLoop;
          if (curRxBoostOn) { curRxBoostOn = false; radio->setRxBoostedGainMode(false); }
        } else if (!curRxBoostOn) {
          curRxBoostOn = true; radio->setRxBoostedGainMode(true);
        }
      }
      uint32_t rxPktId = (uint32_t)rxBuf[IDX_8] | ((uint32_t)rxBuf[IDX_8 + 1] << 8) | ((uint32_t)rxBuf[IDX_8 + 2] << 16) | ((uint32_t)rxBuf[IDX_8 + 3] << 24);
      uint32_t rxFrom  = (uint32_t)rxBuf[IDX_4] | ((uint32_t)rxBuf[IDX_5] << 8) | ((uint32_t)rxBuf[IDX_6] << 16) | ((uint32_t)rxBuf[IDX_7] << 24);
      uint32_t rxTo    = (uint32_t)rxBuf[IDX_0] | ((uint32_t)rxBuf[IDX_1] << 8) | ((uint32_t)rxBuf[IDX_2] << 16) | ((uint32_t)rxBuf[IDX_3] << 24);
      if (!isDuplicateMeshPkt(rxPktId)) {
        addSysLog("LORA-OK", "FreqErr=" + String(fErr, 0) + "Hz\n" + getLoraDynLine(curIrq));
        parseIncomingLoraBytes(rxBuf, len, rssi, snr, getLora1BandTag());
        uint8_t hopL = rxBuf[IDX_12] & 0x07;
        if (hopL > 0 && rxFrom != getOwnNodeNum() && rxTo != getOwnNodeNum()) {
          rxBuf[IDX_12] = (rxBuf[IDX_12] & 0xF8) | (hopL - 1);
          rxBuf[IDX_12 + 3] = (uint8_t)(getOwnNodeNum() & 0xFF);
          if (cfg.loraRebroadcast != 2 && cfg.loraTxEnabled) {
            delay(random(60, 180));
            sendLoraRawBytes(rxBuf, len);
          } else if (cfg.loraDualBridge && lora2Ready && cfg.lora2Enabled && cfg.lora2TxEnabled) {
            sendLora2RawBytes(rxBuf, len);
          }
        }
      }
    } else if (len > 0) {
      String hx = ""; for (size_t k = 0; k < min(len, (size_t)16); k++) { char hb[SZ_16]; snprintf(hb, sizeof(hb), "%02X ", rxBuf[k]); hx += hb; }
      addSysLog("LORA-CRC", "st=" + String(rxState) + " len=" + String(len) + " RSSI=" + String(rssi) + " SNR=" + String(snr, 1) + " FreqErr=" + String(fErr, 0) + "Hz HEX: " + hx + "\n" + getLoraDynLine(curIrq));
    }
    radio->startReceive(); loraRxFlag = false;
  }

  if (lora2Ready && cfg.lora2Enabled && lora2RxFlag && radio2 != nullptr) {
    lora2RxFlag = false;
    uint8_t rxBuf2[SZ_256];
    size_t len2 = radio2->getPacketLength(true);
    int rxSt2 = (len2 > 16 && len2 <= 255) ? radio2->readData(rxBuf2, len2) : RADIOLIB_ERR_RX_TIMEOUT;
    if (rxSt2 == RADIOLIB_ERR_NONE) {
      state.lora2RxCount++; state.ledLoraFlashUntil = millis() + 50UL;
      int rssi2 = (int)radio2->getRSSI(); float snr2 = radio2->getSNR();
      addSysLog("LORA2-OK", "len=" + String(len2) + " RSSI=" + String(rssi2) + " SNR=" + String(snr2, 1));
      parseIncomingLoraBytes(rxBuf2, len2, rssi2, snr2, getLora2BandTag());
      if (cfg.loraDualBridge && loraReady && cfg.loraEnabled && cfg.loraTxEnabled) {
        uint8_t hopL2 = rxBuf2[IDX_12] & 0x07;
        if (hopL2 > 0) { rxBuf2[IDX_12] = (rxBuf2[IDX_12] & 0xF8) | (hopL2 - 1); sendLoraRawBytes(rxBuf2, len2); }
      }
    }
    radio2->startReceive(); lora2RxFlag = false;
  }

  static bool bootScanDone = false;
  if (!bootScanDone && millis() > 8000UL && (loraReady || state.mqttConnected)) {
    bootScanDone = true;
    triggerNodeScan();
  }
  handleMqttLoop();
  static unsigned long lastCleanupMs = 0;
  if (millis() - lastCleanupMs >= 300000UL) {
    lastCleanupMs = millis();
    time_t actLoc = getActiveLocalTime();
    time_t nowUtc = (actLoc > 0) ? (actLoc - cfg.gmtOffsetSec) : time(nullptr);
    if (nowUtc > 1700000000L) {
      uint32_t curEp = (uint32_t)nowUtc;
      bool dbChanged = false, selChanged = false;
      for (auto it = state.loraNodes.begin(); it != state.loraNodes.end(); ) {
        if (it->lastSeenEpoch == 0) { it->lastSeenEpoch = curEp; dbChanged = true; ++it; continue; }
        uint32_t age = (curEp > it->lastSeenEpoch) ? (curEp - it->lastSeenEpoch) : 0;
        if (it->isImported && age >= 86400UL && !it->isHidden) {
          it->isHidden = true;
          dbChanged = true;
        }
        bool expImp = (it->isImported && !it->isFavorite && age >= 1209600UL);
        bool expEcho = (!it->isImported && !it->isFavorite && age >= 604800UL);
        if (expImp || expEcho) {
          addSysLog("NODE-GC", "Удалена нода " + it->id + (expImp ? " (импорт >14д)" : " (без отклика >7д)"));
          if (it->selectedForScreen) selChanged = true;
          it = state.loraNodes.erase(it);
          dbChanged = true;
        } else {
          ++it;
        }
      }
      if (dbChanged) {
        if (selChanged) saveSelectedLoraIds();
        saveNodeDb(true);
        extern void rebuildCarousel();
        rebuildCarousel();
      }
    }
  }
  saveNodeDb(false);
  unsigned long bcnInterval = (unsigned long)max((uint16_t)60, cfg.loraBeaconSec) * 1000UL;
  static unsigned long lastBeaconMs = 0;
  if (cfg.loraRole != 8 && (millis() - lastBeaconMs >= bcnInterval || (lastBeaconMs == 0 && millis() > 15000UL))) {
    lastBeaconMs = millis();
    sendMeshtasticNodeInfo(false);
  }
  unsigned long posInterval = (unsigned long)max((uint16_t)60, cfg.loraPosSec) * 1000UL;
  static unsigned long lastPosMs = 0;
  if (millis() - lastPosMs >= posInterval || (lastPosMs == 0 && millis() > 20000UL)) { lastPosMs = millis(); sendMeshtasticPosition(false); }
  static unsigned long lastAutoTelMs = 0;
  if (cfg.loraTelMin >= 15 && (millis() - lastAutoTelMs >= (unsigned long)cfg.loraTelMin * 60000UL || (lastAutoTelMs == 0 && millis() > 35000UL))) {
    lastAutoTelMs = millis();
    sendMeshtasticTelemetry(false, 0xFFFFFFFF, 0);
    if (!isnan(state.homeTemp) || !isnan(state.homeHum) || !isnan(state.homePress)) { delay(150); sendMeshtasticTelemetry(true, 0xFFFFFFFF, 0); }
    for (int i = 0; i < 4; i++) if (cfg.extSens[i].model > 0 && cfg.extSens[i].toLora) { sendLoraTelemetry(); break; }
    for (auto &n : state.loraNodes) if (n.via == "IP" && (n.bridgeMode == 1 || n.bridgeMode == 3)) { delay(150); relayExternalSensorToLora(n); }
  }
  static unsigned long lastBgPollMs = 0;
  if (loraReady && cfg.loraEnabled && millis() - lastBgPollMs >= 20000UL) {
    lastBgPollMs = millis(); unsigned long now = millis();
    for (auto &n : state.loraNodes) {
      if (!n.id.startsWith("!")) continue;
      uint32_t toN = (uint32_t)strtoul(n.id.substring(1).c_str(), nullptr, 16);
      if (toN == 0) continue;
      bool noName = (n.longName.length() == 0 && (n.shortName.length() == 0 || n.shortName == n.id.substring(n.id.length() - 4)));
      unsigned long nameInt = noName ? 180000UL : 3600000UL;
      if (!n.isHidden && (now - n.lastNameReqMs >= nameInt)) {
        n.lastNameReqMs = now; sendMeshtasticNodeInfo(true, toN); break;
      }
      if (n.selectedForScreen) {
        unsigned long metInt = (n.role == 6) ? 120000UL : (unsigned long)constrain((int)cfg.loraBeaconSec, 60, 1200) * 1000UL;
        if (now - n.lastTelReqMs >= metInt) {
          n.lastTelReqMs = now;
          uint8_t eReq[2] = { 0x1A, 0x00 }; sendMeshtasticFrame(toN, 67, eReq, 2, true); break;
        }
      }
    }
  }
}

#endif

