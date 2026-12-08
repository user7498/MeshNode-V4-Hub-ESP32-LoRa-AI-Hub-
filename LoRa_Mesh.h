#ifndef LORA_MESH_H
#define LORA_MESH_H

#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <RadioLib.h>
#include "mbedtls/aes.h"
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

SPIClass loraSpi(HSPI);
Module* loraHal = nullptr;
SX1262* radio = nullptr;
static bool loraReady = false;
static volatile bool loraRxFlag = false;

WiFiClient mqttNetClient;
static unsigned long lastMqttAttemptMs = 0;
static unsigned long lastMqttPingMs = 0;

// Стандартный ключ канала Meshtastic LongFast (AQ==)
static const uint8_t MESH_DEF_KEY[IDX_16] = {
  0xd4, 0xf1, 0xbb, 0x3a, 0x20, 0x29, 0x07, 0x59,
  0xf0, 0xbc, 0xff, 0xab, 0xcf, 0x4e, 0x69, 0x01
};

#if defined(ESP8266) || defined(ESP32)
  ICACHE_RAM_ATTR
#endif
void onLoraDio1Rise() {
  loraRxFlag = true;
}

uint32_t getOwnNodeNum() {
  uint64_t mac = ESP.getEfuseMac();
  return (uint32_t)(mac & 0xFFFFFFFF);
}

String getOwnNodeId() {
  char buf[SZ_16];
  snprintf(buf, sizeof(buf), "!%08x", getOwnNodeNum());
  return String(buf);
}

void syncSavedLoraIds() {
  String saved = String(cfg.savedLoraIds);
  for (auto &node : state.loraNodes) {
    node.selectedForScreen = (saved.indexOf(node.id) >= 0);
  }
}

void saveSelectedLoraIds() {
  String out = "";
  for (const auto &node : state.loraNodes) {
    if (node.selectedForScreen) {
      if (out.length() > 0) out += ",";
      out += node.id;
    }
  }
  strlcpy(cfg.savedLoraIds, out.c_str(), sizeof(cfg.savedLoraIds));
  saveConfig();
}
void upsertLoraNode(const String &id, const String &sName, const String &via, float t, float h, float p, int rssi, float snr) {
  if (id == getOwnNodeId() || id.length() < 2) return;
  for (auto &n : state.loraNodes) {
    if (n.id == id) {
      if (sName.length() > 0 && sName != "MESH") n.shortName = sName;
      n.via = via;
      if (!isnan(t)) n.temp = t;
      if (!isnan(h)) n.hum = h;
      if (!isnan(p)) n.press = p;
      if (rssi != 0) n.rssi = rssi;
      if (snr != 0.0f) n.snr = snr;
      n.lastSeen = millis();
      return;
    }
  }
  LoraNodeData nd;
  nd.id = id;
  nd.shortName = (sName.length() > 0) ? sName : id.substring(id.length() > 4 ? id.length() - 4 : 0);
  nd.via = via;
  nd.temp = t; nd.hum = h; nd.press = p;
  nd.rssi = rssi; nd.snr = snr;
  nd.lastSeen = millis();
  nd.selectedForScreen = (String(cfg.savedLoraIds).indexOf(id) >= 0);
  state.loraNodes.push_back(nd);
}

void addManualLoraNode(String id, String sName) {
  id.trim(); sName.trim();
  if (id.length() == 0) return;
  if (!id.startsWith("!")) id = "!" + id;
  upsertLoraNode(id, sName.length() > 0 ? sName : id.substring(1), "MANUAL", NAN, NAN, NAN, 0, 0.0f);
  for (auto &n : state.loraNodes) {
    if (n.id == id) n.selectedForScreen = true;
  }
  saveSelectedLoraIds();
}

void mqttWriteUtf8(uint8_t* buf, int &pos, const char* str) {
  uint16_t len = strlen(str);
  buf[pos++] = (len >> 8) & 0xFF;
  buf[pos++] = len & 0xFF;
  memcpy(&buf[pos], str, len);
  pos += len;
}

void mqttPublishJson(const String &subTopic, const String &jsonStr) {
  if (!cfg.mqttEnabled || !state.mqttConnected || !mqttNetClient.connected()) return;
  String topic = String(cfg.mqttTopic);
  int hashIdx = topic.indexOf('#');
  if (hashIdx >= 0) topic = topic.substring(0, hashIdx) + subTopic;
  else topic += "/" + subTopic;

  uint16_t tLen = topic.length(), pLen = jsonStr.length();
  uint32_t remLen = 2 + tLen + pLen;
  if (remLen > 245) return;

  uint8_t pkt[SZ_256];
  int pos = 0;
  pkt[pos++] = 0x30;
  do {
    uint8_t d = remLen % 128;
    remLen /= 128;
    if (remLen > 0) d |= 0x80;
    pkt[pos++] = d;
  } while (remLen > 0);

  pkt[pos++] = (tLen >> 8) & 0xFF;
  pkt[pos++] = tLen & 0xFF;
  memcpy(&pkt[pos], topic.c_str(), tLen); pos += tLen;
  memcpy(&pkt[pos], jsonStr.c_str(), pLen); pos += pLen;
  mqttNetClient.write(pkt, pos);
}
void connectMqttBroker() {
  if (!cfg.mqttEnabled || WiFi.status() != WL_CONNECTED || strlen(cfg.mqttServer) == 0) {
    state.mqttConnected = false; return;
  }
  if (mqttNetClient.connected()) { state.mqttConnected = true; return; }
  if (millis() - lastMqttAttemptMs < 20000UL) return;
  lastMqttAttemptMs = millis();

  if (!mqttNetClient.connect(cfg.mqttServer, cfg.mqttPort, 1200)) {
    state.mqttConnected = false; return;
  }

  uint8_t pkt[SZ_256];
  int pos = 0;
  pkt[pos++] = 0x10; pkt[pos++] = 0;
  pkt[pos++] = 0x00; pkt[pos++] = 0x04;
  pkt[pos++] = 'M'; pkt[pos++] = 'Q'; pkt[pos++] = 'T'; pkt[pos++] = 'T';
  pkt[pos++] = 0x04;
  bool hasAuth = (strlen(cfg.mqttUser) > 0);
  pkt[pos++] = hasAuth ? 0xC2 : 0x02;
  pkt[pos++] = 0x00; pkt[pos++] = 0x3C;

  String cid = "Node_" + String(cfg.nodeShortName) + "_" + String(random(100, 999));
  mqttWriteUtf8(pkt, pos, cid.c_str());
  if (hasAuth) { mqttWriteUtf8(pkt, pos, cfg.mqttUser); mqttWriteUtf8(pkt, pos, cfg.mqttPass); }
  pkt[IDX_1] = pos - 2;
  mqttNetClient.write(pkt, pos);

  delay(80);
  if (mqttNetClient.available() >= 4) {
    uint8_t ack[SZ_16];
    mqttNetClient.read(ack, 4);
    if (ack[IDX_0] == 0x20 && ack[IDX_3] == 0x00) {
      state.mqttConnected = true;
      lastMqttPingMs = millis();
      uint8_t sub[SZ_256];
      int sPos = 0;
      sub[sPos++] = 0x82; sub[sPos++] = 0;
      sub[sPos++] = 0x00; sub[sPos++] = 0x01;
      mqttWriteUtf8(sub, sPos, cfg.mqttTopic);
      sub[sPos++] = 0x00;
      sub[IDX_1] = sPos - 2;
      mqttNetClient.write(sub, sPos);
      return;
    }
  }
  mqttNetClient.stop();
  state.mqttConnected = false;
}

float extractJsonFloat(const String &json, const String &key) {
  int idx = json.indexOf("\"" + key + "\":");
  if (idx < 0) return NAN;
  int start = idx + key.length() + 3;
  while (start < (int)json.length() && (json[start] == ' ' || json[start] == '\"')) start++;
  return json.substring(start).toFloat();
}

String extractJsonStr(const String &json, const String &key) {
  int idx = json.indexOf("\"" + key + "\":");
  if (idx < 0) return "";
  int q1 = json.indexOf("\"", idx + key.length() + 3);
  int q2 = json.indexOf("\"", q1 + 1);
  if (q1 >= 0 && q2 > q1) return json.substring(q1 + 1, q2);
  return "";
}

void handleMqttLoop() {
  if (!cfg.mqttEnabled || WiFi.status() != WL_CONNECTED) { state.mqttConnected = false; return; }
  if (!mqttNetClient.connected()) { state.mqttConnected = false; connectMqttBroker(); return; }

  if (millis() - lastMqttPingMs >= 25000UL) {
    lastMqttPingMs = millis();
    uint8_t ping[IDX_2] = { 0xC0, 0x00 };
    mqttNetClient.write(ping, 2);
  }

  while (mqttNetClient.available() >= 2) {
    uint8_t hdr = mqttNetClient.read();
    uint32_t mult = 1, remLen = 0; uint8_t dig = 0;
    do {
      if (!mqttNetClient.available()) return;
      dig = mqttNetClient.read();
      remLen += (dig & 127) * mult; mult *= 128;
    } while ((dig & 128) != 0);

    if (remLen > 1000) { while (remLen-- > 0 && mqttNetClient.available()) mqttNetClient.read(); continue; }

    uint8_t buf[SZ_1024]; uint32_t readCnt = 0; unsigned long t0 = millis();
    while (readCnt < remLen && (millis() - t0 < 150)) {
      if (mqttNetClient.available()) buf[readCnt++] = mqttNetClient.read();
    }
    buf[readCnt] = 0;

    if ((hdr & 0xF0) == 0x30 && readCnt > 4) {
      uint16_t tLen = (buf[IDX_0] << 8) | buf[IDX_1];
      if (2 + tLen < (int)readCnt) {
        String payload = String((char*)&buf[2 + tLen]);
        if (payload.startsWith("{")) {
          String senderId = extractJsonStr(payload, "sender");
          if (senderId.length() == 0) {
            uint32_t fromNum = (uint32_t)extractJsonFloat(payload, "from");
            if (fromNum > 0) { char idb[SZ_16]; snprintf(idb, sizeof(idb), "!%08x", fromNum); senderId = String(idb); }
          }
          String sName = extractJsonStr(payload, "shortname");
          float t = extractJsonFloat(payload, "temperature");
          float h = extractJsonFloat(payload, "relative_humidity");
          float pHpa = extractJsonFloat(payload, "barometric_pressure");
          if (senderId.length() > 0) upsertLoraNode(senderId, sName, "MQTT", t, h, isnan(pHpa) ? NAN : (pHpa * 0.750062f), 0, 0.0f);
          String msgTxt = extractJsonStr(payload, "text");
          if (msgTxt.length() > 0 && senderId != getOwnNodeId()) {
            String dispName = (sName.length() > 0) ? sName : senderId.substring(senderId.length() - 4);
            addChatMessage(dispName, msgTxt, true);
            if (cfg.forwardLoraToVoice) forwardTextToPcGateway(dispName, msgTxt, true);
          }
        }
      }
    }
  }
}
bool initLoraModule() {
  if (!cfg.loraEnabled) { loraReady = false; return false; }

  loraSpi.begin(cfg.loraSckPin, cfg.loraMisoPin, cfg.loraMosiPin, cfg.loraCsPin);
  loraHal = new Module(cfg.loraCsPin, cfg.loraDio1Pin, cfg.loraRstPin, cfg.loraBusyPin, loraSpi);
  radio = new SX1262(loraHal);

  float bw = 250.0f; uint8_t sf = 11; uint8_t cr = 5;
  switch (cfg.loraModemPreset) {
    case 0: bw = 250.0f; sf = 11; cr = 5; break;
    case 1: bw = 125.0f; sf = 12; cr = 8; break;
    case 2: bw = 125.0f; sf = 11; cr = 8; break;
    case 3: bw = 250.0f; sf = 9;  cr = 5; break;
    case 4: bw = 250.0f; sf = 7;  cr = 5; break;
  }

  radio->tcxoVoltage = RadioLibTCXOVoltage_t::Voltage1V6;
  radio->useRegulatorLDO = false;

  ConfigLoRa_t loraCfg;
  loraCfg.frequency = RADIOLIB_UNIT_MEGA(cfg.loraFreq);
  loraCfg.bandwidth = RADIOLIB_UNIT_KILO(bw);
  loraCfg.spreadingFactor = sf;
  loraCfg.codingRate = cr;
  loraCfg.syncWord = 0x2B;
  loraCfg.power = 22;
  loraCfg.preambleLength = 16;

  if (radio->begin(loraCfg) == RADIOLIB_ERR_NONE) {
    radio->setDio2AsRfSwitch(true);
    radio->setDio1Action(onLoraDio1Rise);
    radio->startReceive();
    loraReady = true;
    return true;
  }
  loraReady = false;
  return false;
}

void sendLoraRawBytes(uint8_t* data, size_t len) {
  if (!loraReady || !cfg.loraEnabled) return;
  radio->standby();
  if (radio->transmit(data, len) == RADIOLIB_ERR_NONE) state.loraTxCount++;
  radio->startReceive();
}

void cryptMeshtasticPayload(uint32_t pktId, uint32_t fromId, const uint8_t* in, uint8_t* out, size_t len) {
  uint8_t nonce[IDX_16] = {0};
  memcpy(&nonce[IDX_0], &pktId, 4);
  memcpy(&nonce[IDX_8], &fromId, 4);
  size_t ncOff = 0;
  uint8_t streamBlk[IDX_16] = {0};
  mbedtls_aes_context aes;
  mbedtls_aes_init(&aes);
  mbedtls_aes_setkey_enc(&aes, MESH_DEF_KEY, 128);
  mbedtls_aes_crypt_ctr(&aes, len, &ncOff, nonce, streamBlk, in, out);
  mbedtls_aes_free(&aes);
}

void sendMeshtasticFrame(uint32_t toNode, uint8_t portnum, const uint8_t* payload, size_t pLen, bool wantResp) {
  if (!loraReady || !cfg.loraEnabled || pLen > 200) return;
  uint32_t fromId = getOwnNodeNum();
  uint32_t pktId = (uint32_t)esp_random();

  uint8_t plain[SZ_256];
  int p = 0;
  plain[p++] = 0x08; plain[p++] = portnum;
  plain[p++] = 0x12; plain[p++] = (uint8_t)pLen;
  memcpy(&plain[p], payload, pLen); p += pLen;
  if (wantResp) { plain[p++] = 0x48; plain[p++] = 0x01; }

  uint8_t frame[SZ_256];
  memset(frame, 0, sizeof(frame));
  memcpy(&frame[IDX_0], &toNode, 4);
  memcpy(&frame[IDX_4], &fromId, 4);
  memcpy(&frame[IDX_8], &pktId, 4);
  frame[IDX_12] = 0x63;
  frame[IDX_12 + 1] = 0x08;

  cryptMeshtasticPayload(pktId, fromId, plain, &frame[IDX_16], p);
  sendLoraRawBytes(frame, IDX_16 + p);
}

void sendMeshtasticNodeInfo(bool wantResp) {
  String ownId = getOwnNodeId();
  String lName = "Hub " + String(cfg.nodeShortName);
  String sName = String(cfg.nodeShortName);
  uint8_t u[SZ_64];
  int p = 0;
  u[p++] = 0x0A; u[p++] = ownId.length();
  memcpy(&u[p], ownId.c_str(), ownId.length()); p += ownId.length();
  u[p++] = 0x12; u[p++] = lName.length();
  memcpy(&u[p], lName.c_str(), lName.length()); p += lName.length();
  u[p++] = 0x1A; u[p++] = sName.length();
  memcpy(&u[p], sName.c_str(), sName.length()); p += sName.length();
  u[p++] = 0x28; u[p++] = 43;
  sendMeshtasticFrame(0xFFFFFFFF, 4, u, p, wantResp);

  if (cfg.mqttEnabled && state.mqttConnected) {
    String j = "{\"from\":" + String(getOwnNodeNum()) + ",\"sender\":\"" + ownId + "\",\"type\":\"nodeinfo\",\"payload\":{\"id\":\"" + ownId + "\",\"longname\":\"" + lName + "\",\"shortname\":\"" + sName + "\"}}";
    mqttPublishJson("2/json/LongFast/" + ownId, j);
  }
}

void sendMeshtasticPosition() {
  int32_t latI = (int32_t)(state.curLat * 10000000.0);
  int32_t lonI = (int32_t)(state.curLon * 10000000.0);
  int32_t altI = (int32_t)state.curAlt;
  uint8_t posBuf[SZ_32];
  int p = 0;
  posBuf[p++] = 0x0D; memcpy(&posBuf[p], &latI, 4); p += 4;
  posBuf[p++] = 0x15; memcpy(&posBuf[p], &lonI, 4); p += 4;
  if (altI != 0) { posBuf[p++] = 0x18; posBuf[p++] = (uint8_t)(altI & 0x7F); }
  sendMeshtasticFrame(0xFFFFFFFF, 3, posBuf, p, false);

  if (cfg.mqttEnabled && state.mqttConnected) {
    String ownId = getOwnNodeId();
    String j = "{\"from\":" + String(getOwnNodeNum()) + ",\"sender\":\"" + ownId + "\",\"type\":\"position\",\"payload\":{\"latitude_i\":" + String(latI) + ",\"longitude_i\":" + String(lonI) + "}}";
    mqttPublishJson("2/json/LongFast/" + ownId, j);
  }
}

void triggerNodeScan() {
  state.loraScanUntil = millis() + 30000UL;
  sendMeshtasticNodeInfo(true);
  delay(120);
  sendMeshtasticPosition();
}

void sendLoraTelemetry() {
  sendMeshtasticNodeInfo(false);
  delay(100);
  sendMeshtasticPosition();
}

void sendLoraTextMessage(const String &text, const String &targetId = "broadcast") {
  if (text.length() == 0) return;
  uint32_t toNode = 0xFFFFFFFF;
  if (targetId != "broadcast" && targetId.length() >= 8) {
    String hexStr = targetId.startsWith("!") ? targetId.substring(1) : targetId;
    toNode = (uint32_t)strtoul(hexStr.c_str(), nullptr, 16);
  }
  if (loraReady && cfg.loraEnabled) {
    sendMeshtasticFrame(toNode, 1, (const uint8_t*)text.c_str(), text.length(), false);
  }
  if (cfg.mqttEnabled && cfg.mqttBridgeLora && state.mqttConnected) {
    String clean = text; clean.replace("\"", "'");
    String ownId = getOwnNodeId();
    mqttPublishJson("2/json/LongFast/" + ownId, "{\"from\":" + String(getOwnNodeNum()) + ",\"sender\":\"" + ownId + "\",\"type\":\"text\",\"payload\":{\"text\":\"" + clean + "\"}}");
  }
}

uint32_t pbReadVarint(const uint8_t* b, size_t len, size_t &idx) {
  uint32_t res = 0; int shift = 0;
  while (idx < len && shift < 32) {
    uint8_t byteVal = b[idx++];
    res |= (uint32_t)(byteVal & 0x7F) << shift;
    if ((byteVal & 0x80) == 0) break;
    shift += 7;
  }
  return res;
}

void parseIncomingLoraBytes(const uint8_t* buf, size_t len, int rssi, float snr) {
  if (len <= IDX_16) return;
  uint32_t toNode   = (uint32_t)buf[IDX_0] | ((uint32_t)buf[IDX_1] << 8) | ((uint32_t)buf[IDX_2] << 16) | ((uint32_t)buf[IDX_3] << 24);
  uint32_t fromNode = (uint32_t)buf[IDX_4] | ((uint32_t)buf[IDX_5] << 8) | ((uint32_t)buf[IDX_6] << 16) | ((uint32_t)buf[IDX_7] << 24);
  uint32_t pktId    = (uint32_t)buf[IDX_8] | ((uint32_t)buf[IDX_8 + 1] << 8) | ((uint32_t)buf[IDX_8 + 2] << 16) | ((uint32_t)buf[IDX_8 + 3] << 24);

  if (fromNode == 0 || fromNode == 0xFFFFFFFF || fromNode == getOwnNodeNum()) return;

  char idBuf[SZ_16];
  snprintf(idBuf, sizeof(idBuf), "!%08x", fromNode);
  String nodeId = String(idBuf);
  String shortTag = nodeId.substring(nodeId.length() - 4);
  upsertLoraNode(nodeId, shortTag, "LoRa", NAN, NAN, NAN, rssi, snr);

  size_t cLen = len - IDX_16;
  if (cLen > 240) cLen = 240;
  uint8_t plain[SZ_256];
  cryptMeshtasticPayload(pktId, fromNode, &buf[IDX_16], plain, cLen);

  uint32_t portnum = 0;
  const uint8_t* payPtr = nullptr;
  size_t payLen = 0, i = 0;
  while (i < cLen) {
    uint32_t tag = pbReadVarint(plain, cLen, i);
    uint32_t field = tag >> 3, wire = tag & 7;
    if (wire == 0) {
      uint32_t val = pbReadVarint(plain, cLen, i);
      if (field == 1) portnum = val;
    } else if (wire == 2) {
      uint32_t l = pbReadVarint(plain, cLen, i);
      if (i + l <= cLen) {
        if (field == 2) { payPtr = &plain[i]; payLen = l; }
        i += l;
      } else break;
    } else if (wire == 5) { i += 4; }
    else if (wire == 1) { i += 8; }
    else break;
  }

  String senderName = shortTag;
  for (const auto &n : state.loraNodes) {
    if (n.id == nodeId) { senderName = n.shortName; break; }
  }

  if (portnum == 1 && payPtr != nullptr && payLen > 0) {
    bool isDm = (toNode == getOwnNodeNum());
    if (toNode == 0xFFFFFFFF || isDm) {
      String msg = "";
      for (size_t k = 0; k < payLen; k++) msg += (char)payPtr[k];
      String label = isDm ? ("[ЛС] " + senderName) : senderName;
      addChatMessage(label, msg, true);
      if (cfg.forwardLoraToVoice) forwardTextToPcGateway(senderName, msg, true);
    }
  } else if (portnum == 4 && payPtr != nullptr && payLen > 0) {
    size_t uIdx = 0;
    while (uIdx < payLen) {
      uint32_t tag = pbReadVarint(payPtr, payLen, uIdx);
      uint32_t f = tag >> 3, w = tag & 7;
      if (w == 2) {
        uint32_t l = pbReadVarint(payPtr, payLen, uIdx);
        if (uIdx + l <= payLen) {
          if (f == 3 && l > 0 && l <= 8) {
            String sn = "";
            for (size_t k = 0; k < l; k++) sn += (char)payPtr[uIdx + k];
            upsertLoraNode(nodeId, sn, "LoRa", NAN, NAN, NAN, rssi, snr);
          }
          uIdx += l;
        } else break;
      } else if (w == 0) { pbReadVarint(payPtr, payLen, uIdx); }
      else break;
    }
  }
}

void updateLoraMesh() {
  if (loraReady && cfg.loraEnabled && loraRxFlag) {
    loraRxFlag = false;
    uint8_t rxBuf[SZ_256];
    int rxState = radio->readData(rxBuf, 0);
    size_t len = radio->getPacketLength();
    if (rxState == RADIOLIB_ERR_NONE && len > 0 && len <= 255) {
      state.loraRxCount++;
      parseIncomingLoraBytes(rxBuf, len, (int)radio->getRSSI(), radio->getSNR());
    }
    radio->startReceive();
  }

  handleMqttLoop();

  static unsigned long lastBeaconMs = 0;
  if (millis() - lastBeaconMs >= 180000UL || lastBeaconMs == 0) {
    lastBeaconMs = millis();
    sendLoraTelemetry();
  }
}

#endif
