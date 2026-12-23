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
Module* loraHal = nullptr;
MeshSX1262* radio = nullptr;

static bool loraReady = false;
static volatile bool loraRxFlag = false;

WiFiClient mqttNetClient;
static unsigned long lastMqttAttemptMs = 0;
static unsigned long lastMqttPingMs = 0;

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
  if (!LittleFS.begin(true)) return;
  File f = LittleFS.open("/nodedb.json", FILE_WRITE);
  if (!f) return;
  f.print("[");
  size_t cnt = 0;
  for (const auto &n : state.loraNodes) {
    if (n.id.length() < 2 || cnt >= 80) continue;
    if (cnt > 0) f.print(",");
    String sN = n.shortName; sN.replace("\"", "'");
    String lN = n.longName;  lN.replace("\"", "'");
    String aN = n.aliasName; aN.replace("\"", "'");
    String nt = n.note;      nt.replace("\"", "'");
    char pkB64[64] = {0}; size_t ol = 0;
    if (n.hasPubKey) mbedtls_base64_encode((uint8_t*)pkB64, sizeof(pkB64), &ol, n.pubKey, SZ_32);
    f.printf("{\"id\":\"%s\",\"sn\":\"%s\",\"ln\":\"%s\",\"al\":\"%s\",\"nt\":\"%s\",\"via\":\"%s\",\"lat\":%.7f,\"lon\":%.7f,\"alt\":%ld,\"rl\":%u,\"hw\":%u,\"hd\":%d,\"fv\":%d,\"mt\":%d,\"ig\":%d,\"zn\":%u,\"br\":%u,\"ts\":%lu,\"imp\":%d,\"pk\":\"%s\"}",
      n.id.c_str(), sN.c_str(), lN.c_str(), aN.c_str(), nt.c_str(), n.via.c_str(),
      n.lat, n.lon, (long)n.alt, n.role, n.hwModel, n.isHidden ? 1 : 0, n.isFavorite ? 1 : 0, n.isMuted ? 1 : 0, n.isIgnored ? 1 : 0, n.zoneTag, n.bridgeMode, (unsigned long)n.lastSeenEpoch, n.isImported ? 1 : 0, pkB64);
    cnt++;
  }
  f.print("]");
  f.close();
}

void loadNodeDb() {
  if (!LittleFS.begin(true) || !LittleFS.exists("/nodedb.json")) return;
  File f = LittleFS.open("/nodedb.json", FILE_READ);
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
    nd.isHidden = ((int)getNum(obj, "hd") != 0); nd.isFavorite = ((int)getNum(obj, "fv") != 0);
    nd.isMuted = ((int)getNum(obj, "mt") != 0); nd.isIgnored = ((int)getNum(obj, "ig") != 0);
    nd.zoneTag = (uint8_t)getNum(obj, "zn"); nd.bridgeMode = (uint8_t)getNum(obj, "br");
    nd.lastSeenEpoch = (uint32_t)getNum(obj, "ts");
    nd.isImported = (nd.via == "IMPORT" || nd.via.length() == 0);
    String pkS = getStr(obj, "pk"); size_t dL = 0;
    if (pkS.length() >= 40 && mbedtls_base64_decode(nd.pubKey, SZ_32, &dL, (const uint8_t*)pkS.c_str(), pkS.length()) == 0 && dL == SZ_32) nd.hasPubKey = true;
    prefs.begin("mesh_ai_hub", true);
    String nvsSn = prefs.getString(nvsNodeKey("sn_", nd.id).c_str(), "");
    String nvsAl = prefs.getString(nvsNodeKey("al_", nd.id).c_str(), "");
    uint8_t nvsRl = prefs.getUChar(nvsNodeKey("rl_", nd.id).c_str(), 0);
    prefs.end();
    if (nvsSn.length() > 0) nd.shortName = utf8Trunc4(nvsSn);
    if (nvsAl.length() > 0) nd.aliasName = nvsAl;
    if (nvsRl > 0) nd.role = nvsRl;
    nd.selectedForScreen = (String(cfg.savedLoraIds).indexOf(id) >= 0);
    state.loraNodes.push_back(nd);
  }
}

void syncSavedLoraIds() {
  loadNodeDb();
  String saved = String(cfg.savedLoraIds);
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
  String out = "";
  for (const auto &node : state.loraNodes) {
    if (node.selectedForScreen) { if (out.length() > 0) out += ","; out += node.id; }
  }
  strlcpy(cfg.savedLoraIds, out.c_str(), sizeof(cfg.savedLoraIds));
  saveConfig();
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
      String customAl = prefs.getString(nvsNodeKey("al_", id).c_str(), "");
      prefs.end();
      bool nmChanged = false;
      if (customSn.length() > 0) { String tSn = utf8Trunc4(customSn); if (n.shortName != tSn) { n.shortName = tSn; nmChanged = true; } }
      else if (!isFallback && sName.length() > 0 && sName != "MESH" && n.shortName != sName) { n.shortName = utf8Trunc4(sName); nmChanged = true; }
      if (customAl.length() > 0) { n.aliasName = customAl; }
      if (lName.length() > 0 && n.longName != lName) { n.longName = lName; nmChanged = true; }
      if (nmChanged) { nodeDbDirty = true; prefs.begin("mesh_ai_hub", false); if (customSn.length() == 0) prefs.putString(nvsNodeKey("sn_", id).c_str(), n.shortName); prefs.putString(nvsNodeKey("ln_", id).c_str(), n.longName); prefs.end(); }
      if (via == "LoRa") {
        if (n.isImported) nodeDbDirty = true;
        n.isImported = false;
        n.via = (n.via.startsWith("MQTT") || n.via == "LoRa/MQTT") ? "LoRa/MQTT" : "LoRa";
        if (rssi != 0) n.rssi = rssi;
        if (snr != 0.0f) n.snr = snr;
        n.lastSeen = millis();
        if (curEp > 0) { n.lastSeenEpoch = curEp; nodeDbDirty = true; }
      } else if (isMqtt) {
        if (n.isImported) nodeDbDirty = true;
        n.isImported = false;
        bool wasLora = (n.via == "LoRa" || n.via == "LoRa/MQTT");
        n.via = wasLora ? "LoRa/MQTT" : "MQTT";
        if (!wasLora || (millis() - n.lastSeen > 60000UL)) n.lastSeen = millis();
        if (curEp > 0) { n.lastSeenEpoch = curEp; nodeDbDirty = true; }
      } else {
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

void mqttPublishBytes(const String &subTopic, const uint8_t* data, size_t dLen) {
  if (!cfg.mqttEnabled || !state.mqttConnected || !mqttNetClient.connected()) return;
  String topic = String(cfg.mqttTopic);
  int hashIdx = topic.indexOf('#');
  if (hashIdx >= 0) topic = topic.substring(0, hashIdx) + subTopic;
  else topic += "/" + subTopic;
  uint16_t tLen = topic.length(); uint32_t remLen = 2 + tLen + dLen;
  if (remLen > 480) return;
  uint8_t pkt[SZ_512]; int pos = 0; pkt[pos++] = 0x30;
  do { uint8_t d = remLen % 128; remLen /= 128; if (remLen > 0) d |= 0x80; pkt[pos++] = d; } while (remLen > 0);
  pkt[pos++] = (tLen >> 8) & 0xFF; pkt[pos++] = tLen & 0xFF;
  memcpy(&pkt[pos], topic.c_str(), tLen); pos += tLen;
  memcpy(&pkt[pos], data, dLen); pos += dLen;
  mqttNetClient.write(pkt, pos);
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

bool connectViaProxy(WiFiClient &cli, const char* dstHost, uint16_t dstPort, uint32_t timeoutMs = 800) {
  if (cfg.proxyType == 0 || strlen(cfg.proxyHost) == 0 || cfg.proxyPort == 0) {
    return cli.connect(dstHost, dstPort, timeoutMs);
  }
  if (!cli.connect(cfg.proxyHost, cfg.proxyPort, timeoutMs)) return false;
  cli.setTimeout(1);
  if (cfg.proxyType == 1) { // HTTP / HTTPS CONNECT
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
    String resp = cli.readStringUntil('\n');
    while (cli.available()) cli.read();
    return (resp.indexOf(" 200") > 0);
  } else if (cfg.proxyType == 2) { // SOCKS4 / 4a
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
    if (cli.available() < 8) { cli.stop(); return false; }
    uint8_t r[8]; cli.read(r, 8);
    return (r[1] == 0x5A);
  } else if (cfg.proxyType == 3) { // SOCKS5
    bool hasAuth = (strlen(cfg.proxyUser) > 0);
    uint8_t gr[4] = { 0x05, (uint8_t)(hasAuth ? 2 : 1), 0x00, 0x02 };
    cli.write(gr, hasAuth ? 4 : 3);
    unsigned long t0 = millis();
    while (millis() - t0 < timeoutMs && cli.available() < 2) delay(5);
    if (cli.available() < 2) { cli.stop(); return false; }
    uint8_t m[2]; cli.read(m, 2);
    if (m[0] != 0x05 || m[1] == 0xFF) { cli.stop(); return false; }
    if (m[1] == 0x02) {
      uint8_t ap[64]; int a = 0; uint8_t uL = strlen(cfg.proxyUser), pL = strlen(cfg.proxyPass);
      ap[a++] = 0x01; ap[a++] = uL; memcpy(&ap[a], cfg.proxyUser, uL); a += uL;
      ap[a++] = pL; memcpy(&ap[a], cfg.proxyPass, pL); a += pL;
      cli.write(ap, a);
      t0 = millis(); while (millis() - t0 < timeoutMs && cli.available() < 2) delay(5);
      uint8_t ar[2] = {0}; if (cli.available() >= 2) cli.read(ar, 2);
      if (ar[1] != 0x00) { cli.stop(); return false; }
    }
    uint8_t hL = strlen(dstHost), rq[96]; int q = 0;
    rq[q++] = 0x05; rq[q++] = 0x01; rq[q++] = 0x00; rq[q++] = 0x03; rq[q++] = hL;
    memcpy(&rq[q], dstHost, hL); q += hL;
    rq[q++] = (dstPort >> 8) & 0xFF; rq[q++] = dstPort & 0xFF;
    cli.write(rq, q);
    t0 = millis(); while (millis() - t0 < timeoutMs && cli.available() < 4) delay(5);
    if (cli.available() < 4) { cli.stop(); return false; }
    uint8_t cr[16]; int nR = cli.read(cr, sizeof(cr));
    return (nR >= 4 && cr[1] == 0x00);
  }
  return false;
}

void connectMqttBroker() {
  if (!cfg.mqttEnabled || WiFi.status() != WL_CONNECTED || strlen(cfg.mqttServer) == 0) { state.mqttConnected = false; return; }
  if (!checkRealInternet()) { state.mqttConnected = false; return; }
  if (mqttNetClient.connected()) { state.mqttConnected = true; return; }
  if (millis() - lastMqttAttemptMs < 20000UL) return;
  lastMqttAttemptMs = millis();
  if (!connectViaProxy(mqttNetClient, cfg.mqttServer, cfg.mqttPort, 800)) {
    addSysLog("MQTT", "Ошибка TCP/Proxy подключения к " + String(cfg.mqttServer)); state.mqttConnected = false; return;
  }
  uint8_t pkt[SZ_256]; int pos = 0;
  pkt[pos++] = 0x10; pkt[pos++] = 0; pkt[pos++] = 0x00; pkt[pos++] = 0x04;
  pkt[pos++] = 'M'; pkt[pos++] = 'Q'; pkt[pos++] = 'T'; pkt[pos++] = 'T'; pkt[pos++] = 0x04;
  bool hasAuth = (strlen(cfg.mqttUser) > 0);
  pkt[pos++] = hasAuth ? 0xC2 : 0x02; pkt[pos++] = 0x00; pkt[pos++] = 0x3C;
  String cid = "Node_" + String(cfg.nodeShortName) + "_" + String(random(100, 999));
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
      if (!subTop.endsWith("#")) { if (!subTop.endsWith("/")) subTop += "/"; subTop += "#"; }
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

void sendMeshtasticFrame(uint32_t toNode, uint8_t portnum, const uint8_t* payload, size_t pLen, bool wantResp, uint32_t reqId);
void sendMeshtasticNodeInfo(bool wantResp, uint32_t toNode, uint32_t reqId);
void sendMeshtasticPosition(bool wantResp, uint32_t toNode, uint32_t reqId);
void sendMeshtasticTelemetry(bool isEnv, uint32_t toNode, uint32_t reqId);

void decodeMeshtasticData(uint32_t fromNode, uint32_t toNode, const uint8_t* plain, size_t cLen, const String &via, int rssi, float snr, uint32_t pktId = 0, bool wantAck = false) {
  if (fromNode == 0 || fromNode == 0xFFFFFFFF || fromNode == getOwnNodeNum()) return;
  char idBuf[SZ_16]; snprintf(idBuf, sizeof(idBuf), "!%08x", fromNode);
  String nodeId = String(idBuf), shortTag = nodeId.substring(nodeId.length() - 4);
  upsertLoraNode(nodeId, shortTag, via, NAN, NAN, NAN, rssi, snr, "", true);
  uint32_t portnum = 0; bool wantResp = false; const uint8_t* payPtr = nullptr; size_t payLen = 0, i = 0;
  while (i < cLen) {
    uint32_t tag = pbReadVarint(plain, cLen, i); uint32_t f = tag >> 3, w = tag & 7;
    if (w == 0) { uint32_t v = pbReadVarint(plain, cLen, i); if (f == 1) portnum = v; else if (f == 3) wantResp = (v != 0); }
    else if (w == 2) { uint32_t l = pbReadVarint(plain, cLen, i); if (i + l <= cLen) { if (f == 2) { payPtr = &plain[i]; payLen = l; } i += l; } else break; }
    else if (w == 5) i += 4; else if (w == 1) i += 8; else break;
  }
  if (portnum == 5 && payPtr && payLen >= 2) {
    uint32_t errCode = 0; size_t rp = 0;
    while (rp < payLen) { uint32_t t = pbReadVarint(payPtr, payLen, rp); if ((t & 7) == 0) { uint32_t v = pbReadVarint(payPtr, payLen, rp); if ((t >> 3) == 3) errCode = v; } else break; }
    addSysLog("MESH-PKT", nodeId + " port=5 (ACK/ERR=" + String(errCode) + ") via=" + via);
  } else {
    addSysLog("MESH-PKT", nodeId + " port=" + String(portnum) + " len=" + String(payLen) + " via=" + via);
  }
  if (via == "LoRa" && toNode == getOwnNodeNum() && pktId > 0) {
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
      uint8_t vBit = via.startsWith("MQTT") ? 2 : 1;
      if (isDm && via == "LoRa") { extern void tryUnlockAdminByLora(int rssi, const String &msgText); tryUnlockAdminByLora(rssi, msg); }
      String dispSender = isDm ? ("[ЛС] " + sName) : sName;
      bool mergedDup = false;
      for (int idx = (int)state.chatHistory.size() - 1; idx >= 0 && idx >= (int)state.chatHistory.size() - 12; idx--) {
        if (state.chatHistory[idx].text == msg && (state.chatHistory[idx].sender == dispSender || state.chatHistory[idx].sender.endsWith(shortTag))) {
          state.chatHistory[idx].viaMask |= vBit;
          mergedDup = true;
          break;
        }
      }
      if (!mergedDup) {
        addChatMessage(dispSender, msg, true, vBit);
        if (isMut) state.newChatAlert = false;
        if (cfg.forwardLoraToVoice && !isMut) forwardTextToPcGateway(sName, msg, true);
      }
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
          bool ex = false; for (const auto &x : state.loraNodes) if (x.id == nbId) { ex = true; break; }
          if (!ex) {
            upsertLoraNode(nbId, nbId.substring(nbId.length() - 4), via, NAN, NAN, NAN, 0, nbSnr, "", true);
            for (auto &x : state.loraNodes) if (x.id == nbId) { x.isHidden = true; prefs.begin("mesh_ai_hub", false); prefs.putBool(("hd_" + nbId).c_str(), true); prefs.end(); break; }
          }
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
      upsertLoraNode(nodeId, "", via, NAN, NAN, NAN, rssi, snr, "", via == "MQTT");
      for (auto &n : state.loraNodes) {
        if (n.id == nodeId) { n.lat = latI / 10000000.0; n.lon = lonI / 10000000.0; n.alt = altI; nodeDbDirty = true; break; }
      }
    }
  }
}
void parseMqttServiceEnvelope(const uint8_t* b, size_t len) {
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
  String viaLabel = "MQTT";
  uint32_t fromId = 0, toId = 0xFFFFFFFF, pktId = 0;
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
    } else if (w == 0) pbReadVarint(mp, mpLen, m); else break;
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
}

void handleMqttLoop() {
  if (!cfg.mqttEnabled || WiFi.status() != WL_CONNECTED || !state.hasInternet) { state.mqttConnected = false; return; }
  if (!mqttNetClient.connected()) { state.mqttConnected = false; connectMqttBroker(); return; }
  if (millis() - lastMqttPingMs >= 25000UL) {
    lastMqttPingMs = millis(); uint8_t ping[IDX_2] = { 0xC0, 0x00 }; mqttNetClient.write(ping, 2);
  }
  while (mqttNetClient.available() >= 2) {
    uint8_t hdr = mqttNetClient.read();
    uint32_t mult = 1, remLen = 0; uint8_t dig = 0;
    do { if (!mqttNetClient.available()) return; dig = mqttNetClient.read(); remLen += (dig & 127) * mult; mult *= 128; } while ((dig & 128) != 0);
    if (remLen > 1000) { while (remLen-- > 0 && mqttNetClient.available()) mqttNetClient.read(); continue; }
    uint8_t buf[SZ_1024]; uint32_t readCnt = 0; unsigned long t0 = millis();
    while (readCnt < remLen && (millis() - t0 < 150)) if (mqttNetClient.available()) buf[readCnt++] = mqttNetClient.read();
    buf[readCnt] = 0;
    if ((hdr & 0xF0) == 0x30 && readCnt > 4) {
      uint16_t tLen = (buf[IDX_0] << 8) | buf[IDX_1];
      if (2 + tLen < (int)readCnt) {
        const uint8_t* pay = &buf[2 + tLen]; size_t paySz = readCnt - (2 + tLen);
        if (pay[IDX_0] != '{') parseMqttServiceEnvelope(pay, paySz);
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
  if (!cfg.loraEnabled) { loraReady = false; return false; }
  if (cfg.loraVextPin > 0 && cfg.loraVextPin != 255) { pinMode(cfg.loraVextPin, OUTPUT); digitalWrite(cfg.loraVextPin, LOW); delay(15); }
  if (cfg.loraFemPwrPin > 0 && cfg.loraFemPwrPin != 255) { pinMode(cfg.loraFemPwrPin, OUTPUT); digitalWrite(cfg.loraFemPwrPin, HIGH); }
  if (cfg.loraFemCsdPin > 0 && cfg.loraFemCsdPin != 255) { pinMode(cfg.loraFemCsdPin, OUTPUT); digitalWrite(cfg.loraFemCsdPin, HIGH); }
  bool hasRxPin = (cfg.loraFemRxPin > 0 && cfg.loraFemRxPin != 255);
  bool twoPinFem = hasRxPin && (cfg.loraFemTxPin > 0 && cfg.loraFemTxPin != 255);
  if (hasRxPin && !twoPinFem) { pinMode(cfg.loraFemRxPin, OUTPUT); digitalWrite(cfg.loraFemRxPin, LOW); }
  pinMode(cfg.loraDio1Pin, INPUT);
  loraSpi.begin(cfg.loraSckPin, cfg.loraMisoPin, cfg.loraMosiPin, cfg.loraCsPin);
  SPISettings slowSpi(2000000, MSBFIRST, SPI_MODE0);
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
  const float tcxoVolts[5] = { 0.0f, 1.8f, 2.4f, 3.0f, 3.3f };
  uint8_t tIdx = (cfg.loraTcxo < 5) ? cfg.loraTcxo : 1;
  float slotMHz = (cfg.loraChanNum > 0) ? ((cfg.loraChanNum - 1) * (bw / 1000.0f)) : 0.0f;
  float realFreq = cfg.loraFreq + slotMHz + (cfg.loraFreqOffset / 1000.0f);
  int st = radio->begin(realFreq, bw, sf, cr, 0x2B, cfg.loraTxPower, 16, tcxoVolts[tIdx], cfg.loraUseLdo);
  if (st == RADIOLIB_ERR_NONE) {
    radio->calibrateImage(realFreq);
    radio->setCRC(true);
    radio->setPreambleLength(16);
    radio->setCurrentLimit(140.0); radio->setDio2AsRfSwitch(true);
    if (cfg.loraLdro == 1) radio->forceLDRO(false); else if (cfg.loraLdro == 2) radio->forceLDRO(true);
    curRxBoostOn = (cfg.loraRxBoost == 1);
    radio->setRxBoostedGainMode(curRxBoostOn);
    radio->setDio1Action(onLoraDio1Rise); radio->startReceive();
    loraReady = true; state.loraDebug = "SX1262 OK (" + String(realFreq, 3) + " MHz)";
  } else {
    loraReady = false; state.loraDebug = "ERR: " + String(st);
  }
  addSysLog("LORA", "Init st=" + String(st) + " Freq=" + String(realFreq, 4) + (cfg.loraUseLdo ? " LDO" : " DCDC") + "\n" + getLoraConstLine(realFreq, bw, sf, cr));
  return loraReady;
}

void sendLoraRawBytes(uint8_t* data, size_t len) {
  if (!loraReady || !cfg.loraEnabled || !cfg.loraTxEnabled) return;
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

void publishMqttServiceEnvelope(uint32_t toNode, uint32_t pktId, const uint8_t* encData, size_t encLen) {
  if (!cfg.mqttEnabled || !state.mqttConnected || !cfg.loraChanUplink) return;
  uint32_t fromId = getOwnNodeNum(); String ownId = getOwnNodeId();
  String chName = (strlen(cfg.loraChanName) > 0) ? String(cfg.loraChanName) : String("LongFast");
  uint8_t hop = (cfg.loraHopLimit > 7) ? 3 : cfg.loraHopLimit;
  uint8_t mp[SZ_256]; int m = 0;
  mp[m++] = 0x0D; memcpy(&mp[m], &fromId, 4); m += 4;
  mp[m++] = 0x15; memcpy(&mp[m], &toNode, 4); m += 4;
  mp[m++] = 0x2A; pbWriteVarint(mp, m, encLen); memcpy(&mp[m], encData, encLen); m += encLen;
  mp[m++] = 0x35; memcpy(&mp[m], &pktId, 4); m += 4;
  mp[m++] = 0x48; mp[m++] = hop; mp[m++] = 0x78; mp[m++] = hop;
  mp[m++] = 0x98; mp[m++] = 0x01; mp[m++] = (toNode == 0xFFFFFFFF) ? 0x00 : (uint8_t)(toNode & 0xFF);
  uint8_t env[SZ_512]; int e = 0;
  env[e++] = 0x0A; pbWriteVarint(env, e, m); memcpy(&env[e], mp, m); e += m;
  env[e++] = 0x12; env[e++] = chName.length(); memcpy(&env[e], chName.c_str(), chName.length()); e += chName.length();
  env[e++] = 0x1A; env[e++] = ownId.length(); memcpy(&env[e], ownId.c_str(), ownId.length()); e += ownId.length();
  mqttPublishBytes("2/e/" + chName + "/" + ownId, env, e);
}

void sendMeshtasticFrame(uint32_t toNode, uint8_t portnum, const uint8_t* payload, size_t pLen, bool wantResp, uint32_t reqId = 0) {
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
  if (cfg.mqttEnabled && cfg.mqttBridgeLora && cfg.loraChanUplink) publishMqttServiceEnvelope(toNode, pktId, &frame[IDX_16], encLen);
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
  if (!wantResp) {
    uint8_t pub[SZ_32]; size_t dLen = 0;
    if (mbedtls_base64_decode(pub, SZ_32, &dLen, (const uint8_t*)cfg.loraPubKey, strlen(cfg.loraPubKey)) == 0 && dLen == SZ_32) {
      u[p++] = 0x42; u[p++] = SZ_32; memcpy(&u[p], pub, SZ_32); p += SZ_32;
    }
  }
  sendMeshtasticFrame(toNode, 4, u, p, wantResp, reqId);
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
  if (queryType == 1) sendMeshtasticNodeInfo(true, 0xFFFFFFFF);
  else if (queryType == 2) sendMeshtasticPosition(true, toNode);
  else if (queryType == 3) { uint8_t tr[2] = { 0x08, 0x00 }; sendMeshtasticFrame(toNode, 70, tr, 2, true); }
  else if (queryType == 4) { uint8_t e[2] = { 0x1A, 0x00 }; sendMeshtasticFrame(toNode, 67, e, 2, true); }
  else if (queryType == 5) { uint8_t d[2] = { 0x12, 0x00 }; sendMeshtasticFrame(toNode, 67, d, 2, true); }
  else if (queryType == 6) sendMeshtasticFrame(toNode, 71, nullptr, 0, true);
}

void triggerNodeScan() {
  state.loraScanUntil = millis() + 30000UL;
  sendMeshtasticNodeInfo(true, 0xFFFFFFFF); delay(1200);
  sendMeshtasticPosition(true, 0xFFFFFFFF); delay(1200);
  uint8_t eReq[2] = { 0x1A, 0x00 }; sendMeshtasticFrame(0xFFFFFFFF, 67, eReq, 2, true);
}

void sendLoraTelemetry() {
  sendMeshtasticNodeInfo(false); delay(100); sendMeshtasticPosition(false);
  for (int i = 0; i < 4; i++) {
    if (cfg.extSens[i].model == 0 || !cfg.extSens[i].toLora) continue;
    if (isnan(state.extTemp[i]) && isnan(state.extHum[i]) && isnan(state.extPress[i])) continue;
    uint8_t sub[SZ_64]; int s = 0;
    if (!isnan(state.extTemp[i])) { sub[s++] = 0x0D; memcpy(&sub[s], &state.extTemp[i], 4); s += 4; }
    if (!isnan(state.extHum[i]))  { sub[s++] = 0x15; memcpy(&sub[s], &state.extHum[i], 4); s += 4; }
    if (!isnan(state.extPress[i])) { float hpa = state.extPress[i] * 1.33322f; sub[s++] = 0x1D; memcpy(&sub[s], &hpa, 4); s += 4; }
    uint8_t tb[SZ_128]; int p = 0;
    uint32_t nowUtc = (uint32_t)((getCurrentGpsEpoch() > 0) ? getCurrentGpsEpoch() : getCurrentNetEpoch());
    if (nowUtc > 0) { tb[p++] = 0x0D; memcpy(&tb[p], &nowUtc, 4); p += 4; }
    tb[p++] = 0x1A; pbWriteVarint(tb, p, s); memcpy(&tb[p], sub, s); p += s;
    delay(120); sendMeshtasticFrame(0xFFFFFFFF, 67, tb, p, false);
    String al = String(cfg.extSens[i].alias); al.trim();
    if (al.length() > 0) {
      String msg = al + ":";
      if (!isnan(state.extTemp[i])) msg += " " + fmtTemp(state.extTemp[i]);
      if (!isnan(state.extHum[i]))  msg += " " + String(state.extHum[i], 0) + "%";
      if (!isnan(state.extPress[i])) msg += " " + fmtPress(state.extPress[i]);
      delay(120); sendMeshtasticFrame(0xFFFFFFFF, 1, (const uint8_t*)msg.c_str(), msg.length(), false);
    }
  }
}

void sendLoraTextMessage(const String &text, const String &targetId = "broadcast") {
  if (text.length() == 0) return;
  uint32_t toNode = 0xFFFFFFFF;
  if (targetId != "broadcast" && targetId.length() >= 8) {
    String hexStr = targetId.startsWith("!") ? targetId.substring(1) : targetId;
    toNode = (uint32_t)strtoul(hexStr.c_str(), nullptr, 16);
  }
  sendMeshtasticFrame(toNode, 1, (const uint8_t*)text.c_str(), text.length(), false);
}

void parseIncomingLoraBytes(const uint8_t* buf, size_t len, int rssi, float snr) {
  String hexStr = ""; size_t dumpLen = (len > 24) ? 24 : len;
  for (size_t k = 0; k < dumpLen; k++) { char hb[SZ_16]; snprintf(hb, sizeof(hb), "%02X ", buf[k]); hexStr += hb; }
  addSysLog("LORA-RX", "len=" + String(len) + " RSSI=" + String(rssi) + " SNR=" + String(snr, 1) + " HEX: " + hexStr);
  if (len <= IDX_16) return;
  uint32_t toNode   = (uint32_t)buf[IDX_0] | ((uint32_t)buf[IDX_1] << 8) | ((uint32_t)buf[IDX_2] << 16) | ((uint32_t)buf[IDX_3] << 24);
  uint32_t fromNode = (uint32_t)buf[IDX_4] | ((uint32_t)buf[IDX_5] << 8) | ((uint32_t)buf[IDX_6] << 16) | ((uint32_t)buf[IDX_7] << 24);
  uint32_t pktId    = (uint32_t)buf[IDX_8] | ((uint32_t)buf[IDX_8 + 1] << 8) | ((uint32_t)buf[IDX_8 + 2] << 16) | ((uint32_t)buf[IDX_8 + 3] << 24);
  uint8_t chHash    = buf[IDX_12 + 1];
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
  int8_t hops = (hopSt >= hopLim && hopSt > 0) ? (int8_t)(hopSt - hopLim) : 0;
  bool wantAck = ((buf[IDX_12] & 0x08) != 0);
  decodeMeshtasticData(fromNode, toNode, plain, cLen, "LoRa", rssi, snr, pktId, wantAck);
  char fH[SZ_16]; snprintf(fH, sizeof(fH), "!%08x", fromNode);
  for (auto &n : state.loraNodes) if (n.id == String(fH)) { n.hopsAway = hops; break; }
}

void updateLoraMesh() {
  if (loraReady && cfg.loraEnabled && loraRxFlag) {
    loraRxFlag = false;
    uint16_t curIrq = radio->getIrqFlags();
    if (curIrq == 0 || (curIrq & RADIOLIB_SX126X_IRQ_HEADER_ERR)) { radio->startReceive(); return; }
    uint8_t rxBuf[SZ_256];
    size_t len = radio->getPacketLength(true);
    int rxState = (len > 0 && len <= 255) ? radio->readData(rxBuf, len) : RADIOLIB_ERR_RX_TIMEOUT;
    float fErr = radio->getFrequencyError(), snr = radio->getSNR(); int rssi = (int)radio->getRSSI();
    if (rxState == RADIOLIB_ERR_NONE && len > 16 && len <= 255) {
      state.loraRxCount++; state.ledLoraFlashUntil = millis() + 50UL;
      addSysLog("LORA-OK", "FreqErr=" + String(fErr, 0) + "Hz\n" + getLoraDynLine(curIrq));
      parseIncomingLoraBytes(rxBuf, len, rssi, snr);
    } else if (len > 0) {
      String hx = ""; for (size_t k = 0; k < min(len, (size_t)16); k++) { char hb[SZ_16]; snprintf(hb, sizeof(hb), "%02X ", rxBuf[k]); hx += hb; }
      addSysLog("LORA-CRC", "st=" + String(rxState) + " len=" + String(len) + " RSSI=" + String(rssi) + " SNR=" + String(snr, 1) + " FreqErr=" + String(fErr, 0) + "Hz HEX: " + hx + "\n" + getLoraDynLine(curIrq));
      if (cfg.loraRxBoost == 2) {
       if (rssi > -52 && curRxBoostOn) { curRxBoostOn = false; radio->setRxBoostedGainMode(false); }
        else if (rssi < -88 && !curRxBoostOn) { curRxBoostOn = true; radio->setRxBoostedGainMode(true); }
      }
    }
    radio->startReceive(); loraRxFlag = false;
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
      if (!n.id.startsWith("!") || n.via == "MQTT") continue;
      uint32_t toN = (uint32_t)strtoul(n.id.substring(1).c_str(), nullptr, 16);
      if (toN == 0) continue;
      bool noName = (n.longName.length() == 0 && (n.shortName.length() == 0 || n.shortName == n.id.substring(n.id.length() - 4)));
      unsigned long nameInt = noName ? 300000UL : 3600000UL;
      if (!n.isHidden && (now - n.lastNameReqMs >= nameInt)) {
        n.lastNameReqMs = now; sendMeshtasticNodeInfo(true, 0xFFFFFFFF); break;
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
