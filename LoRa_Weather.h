#ifndef LORA_WEATHER_H
#define LORA_WEATHER_H

#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <RadioLib.h>
#include "mbedtls/aes.h"
#include "Config.h"
#include "Sensors_NTP.h"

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

// Стандартный ключ Meshtastic LongFast (AQ==)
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

inline String getNowTimeHM() {
  time_t t = getActiveLocalTime();
  if (t <= 0) return "--:--";
  struct tm ti;
  gmtime_r(&t, &ti);
  char buf[SZ_16];
  snprintf(buf, sizeof(buf), "%02d:%02d", ti.tm_hour, ti.tm_min);
  return String(buf);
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
void addChatMessage(const String &sender, const String &text, bool isIncomingLora) {
  ChatMessage m;
  m.sender = sender;
  m.text = text;
  m.timeStr = getNowTimeHM();
  m.isIncomingLora = isIncomingLora;
  state.chatHistory.push_back(m);
  if (state.chatHistory.size() > 25) state.chatHistory.erase(state.chatHistory.begin());
  state.newChatAlert = true;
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

void forwardTextToPcGateway(const String &sender, const String &text, bool speakAloud) {
  if (!cfg.aiGatewayEnabled || WiFi.status() != WL_CONNECTED) return;
  if (speakAloud) { state.voiceListening = true; state.voiceActiveUntil = millis() + 6000; }
  HTTPClient http;
  String url = "http://" + String(cfg.pcHostIp) + ":" + String(cfg.bridgePort) + "/lora_event";
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(1200);
  String cleanTxt = text; cleanTxt.replace("\"", "'");
  String payload = "{\"sender\":\"" + sender + "\",\"text\":\"" + cleanTxt + "\",\"speak\":" + String(speakAloud ? "true" : "false") + "}";
  int code = http.POST(payload);
  state.pcOnline = (code > 0 && code < 400);
  http.end();
}

void triggerJarvisWake() {
  state.voiceListening = true;
  state.voiceActiveUntil = millis() + 8000;
  state.facePhraseRuntime = "Слушаю...";
  forwardTextToPcGateway("STATION", "WAKE_JARVIS", true);
}

String askKoboldAi(const String &promptText) {
  if (!cfg.aiGatewayEnabled || WiFi.status() != WL_CONNECTED) return "ПК/Wi-Fi недоступен";
  state.voiceListening = true;
  state.voiceActiveUntil = millis() + 8000;

  HTTPClient http;
  String url = "http://" + String(cfg.pcHostIp) + ":" + String(cfg.koboldPort) + "/api/v1/generate";
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(30000);

  String cleanPrompt = promptText; cleanPrompt.replace("\"", "'"); cleanPrompt.replace("\n", " ");
  String payload = "{\"prompt\":\"Пользователь: " + cleanPrompt + "\\nДжарвис (ответь кратко):\",\"max_length\":45,\"temperature\":0.7}";
  int code = http.POST(payload);
  String reply = "";
  if (code == 200) {
    state.pcOnline = true;
    String resp = http.getString();
    int idx = resp.indexOf("\"text\":");
    if (idx >= 0) {
      int q1 = resp.indexOf("\"", idx + 7), q2 = resp.indexOf("\"", q1 + 1);
      if (q1 >= 0 && q2 > q1) { reply = resp.substring(q1 + 1, q2); reply.replace("\\n", " "); reply.trim(); }
    }
  } else {
    state.pcOnline = false;
    reply = "Ошибка KoboldCpp (" + String(code) + ")";
  }
  http.end();
  if (reply.length() > 0) { addChatMessage("AI", reply, false); state.facePhraseRuntime = reply.substring(0, 60); }
  return reply;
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

void sendLoraRawPacket(const String &pkt) {
  sendLoraRawBytes(const_cast<uint8_t*>((const uint8_t*)pkt.c_str()), pkt.length());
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
  frame[IDX_12 + 1] = 0x08; // LongFast default channel hash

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
  u[p++] = 0x28; u[p++] = 43; // HELTEC_V3/V4 hw_model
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
  static unsigned long lastWeatherMs = 0;
  unsigned long retryInterval = state.weatherOk ? 600000UL : 20000UL;
  if (WiFi.status() == WL_CONNECTED && (millis() - lastWeatherMs >= retryInterval || lastWeatherMs == 0)) {
    lastWeatherMs = millis();
    fetchInternetWeather();
  }
}
// Отправка стандартного широковещательного запроса Meshtastic NodeInfo (want_response=true)
void sendMeshtasticNodeInfoReq() {
  if (!loraReady || !cfg.loraEnabled) return;
  uint32_t fromId = getOwnNodeNum();
  uint32_t pktId = (uint32_t)esp_random();
  uint8_t frame[SZ_64];
  memset(frame, 0, sizeof(frame));

  // 16-байтный открытый заголовок Meshtastic (Broadcast 0xFFFFFFFF, channel hash 0x08 = LongFast)
  frame[IDX_0] = 0xFF; frame[IDX_1] = 0xFF; frame[IDX_2] = 0xFF; frame[IDX_3] = 0xFF;
  memcpy(&frame[IDX_4], &fromId, 4);
  memcpy(&frame[IDX_8], &pktId, 4);
  frame[IDX_12] = 0x63; // hop_limit=3, hop_start=3
  frame[IDX_12 + 1] = 0x08; // channel LongFast

  // Protobuf Data: portnum=4 (NODEINFO_APP), user.id="!xxxx", want_response=true
  String ownId = getOwnNodeId();
  uint8_t plain[SZ_32];
  int p = 0;
  plain[p++] = 0x08; plain[p++] = 0x04; // portnum = 4
  plain[p++] = 0x12; plain[p++] = 15;   // payload len
  plain[p++] = 0x0A; plain[p++] = 9;    // user.id
  memcpy(&plain[p], ownId.c_str(), 9); p += 9;
  plain[p++] = 0x18; plain[p++] = 4;    // user.short_name
  char sn[IDX_5] = {0};
  strncpy(sn, cfg.nodeShortName, 4);
  memcpy(&plain[p], sn, 4); p += 4;
  plain[p++] = 0x48; plain[p++] = 0x01; // want_response = true

  // Шифрование AES-128-CTR стандартным ключом Meshtastic AQ==
  uint8_t nonce[IDX_16] = {0};
  memcpy(&nonce[IDX_0], &pktId, 4);
  memcpy(&nonce[IDX_8], &fromId, 4);
  size_t ncOff = 0;
  uint8_t streamBlk[IDX_16] = {0};
  mbedtls_aes_context aes;
  mbedtls_aes_init(&aes);
  mbedtls_aes_setkey_enc(&aes, MESH_DEF_KEY, 128);
  mbedtls_aes_crypt_ctr(&aes, p, &ncOff, nonce, streamBlk, plain, &frame[IDX_16]);
  mbedtls_aes_free(&aes);

  sendLoraRawBytes(frame, IDX_16 + p);
}

void triggerNodeScan() {
  state.loraScanUntil = millis() + 30000UL;
  sendMeshtasticNodeInfoReq();
  delay(80);
  sendLoraRawPacket("SCAN|" + getOwnNodeId() + "|" + String(cfg.nodeShortName));
  if (cfg.mqttEnabled && state.mqttConnected) {
    mqttPublishJson("scan", "{\"from\":\"" + getOwnNodeId() + "\",\"shortname\":\"" + String(cfg.nodeShortName) + "\",\"type\":\"scan\"}");
  }
}

void sendLoraTelemetry() {
  if (!loraReady || !cfg.loraEnabled) return;
  String pkt = "TLM|" + getOwnNodeId() + "|" + String(cfg.nodeShortName) + "|";
  pkt += (isnan(state.homeTemp) ? "nan" : String(state.homeTemp, 1)) + "|";
  pkt += (isnan(state.homeHum) ? "nan" : String(state.homeHum, 0)) + "|";
  pkt += (isnan(state.homePress) ? "nan" : String(state.homePress, 0));
  sendLoraRawPacket(pkt);
}

void sendLoraTextMessage(const String &text) {
  if (text.length() == 0) return;
  if (loraReady && cfg.loraEnabled) {
    sendLoraRawPacket("MSG|" + getOwnNodeId() + "|" + String(cfg.nodeShortName) + "|3|" + text);
  }
  if (cfg.mqttEnabled && cfg.mqttBridgeLora && state.mqttConnected) {
    String clean = text; clean.replace("\"", "'");
    mqttPublishJson("chat", "{\"sender\":\"" + getOwnNodeId() + "\",\"shortname\":\"" + String(cfg.nodeShortName) + "\",\"type\":\"text\",\"text\":\"" + clean + "\"}");
  }
}

void parseIncomingLoraBytes(const uint8_t* buf, size_t len, int rssi, float snr) {
  if (len < 4) return;
  bool isText = (len >= 5 && (
    (buf[IDX_0] == 'T' && buf[IDX_1] == 'L' && buf[IDX_2] == 'M' && buf[IDX_3] == '|') ||
    (buf[IDX_0] == 'M' && buf[IDX_1] == 'S' && buf[IDX_2] == 'G' && buf[IDX_3] == '|') ||
    (buf[IDX_0] == 'S' && buf[IDX_1] == 'C' && buf[IDX_2] == 'A' && buf[IDX_3] == 'N')
  ));

  if (isText) {
    String raw = "";
    for (size_t i = 0; i < len; i++) raw += (char)buf[i];
    if (raw.startsWith("SCAN|")) {
      int p1 = raw.indexOf('|', 5);
      if (p1 > 0) { upsertLoraNode(raw.substring(5, p1), raw.substring(p1 + 1), "LoRa", NAN, NAN, NAN, rssi, snr); sendLoraTelemetry(); }
      return;
    }
    if (raw.startsWith("TLM|")) {
      int p1 = raw.indexOf('|', 4), p2 = raw.indexOf('|', p1 + 1), p3 = raw.indexOf('|', p2 + 1), p4 = raw.indexOf('|', p3 + 1);
      if (p1 > 0 && p2 > p1 && p3 > p2 && p4 > p3) {
        String sT = raw.substring(p2 + 1, p3), sH = raw.substring(p3 + 1, p4), sP = raw.substring(p4 + 1);
        upsertLoraNode(raw.substring(4, p1), raw.substring(p1 + 1, p2), "LoRa",
          (sT == "nan") ? NAN : sT.toFloat(), (sH == "nan") ? NAN : sH.toFloat(), (sP == "nan") ? NAN : sP.toFloat(), rssi, snr);
      }
      return;
    }
    if (raw.startsWith("MSG|")) {
      int p1 = raw.indexOf('|', 4), p2 = raw.indexOf('|', p1 + 1), p3 = raw.indexOf('|', p2 + 1);
      if (p1 > 0 && p2 > p1 && p3 > p2) {
        String id = raw.substring(4, p1);
        if (id == getOwnNodeId()) return;
        String sName = raw.substring(p1 + 1, p2);
        String text = raw.substring(p3 + 1);
        upsertLoraNode(id, sName, "LoRa", NAN, NAN, NAN, rssi, snr);
        addChatMessage(sName, text, true);
        if (cfg.forwardLoraToVoice) forwardTextToPcGateway(sName, text, true);
      }
      return;
    }
  }

  // Бинарный пакет Meshtastic (извлекаем ID отправителя из байтов 4..7)
  if (len >= 16) {
    uint32_t fromNode = (uint32_t)buf[IDX_4] | ((uint32_t)buf[IDX_5] << 8) | ((uint32_t)buf[IDX_6] << 16) | ((uint32_t)buf[IDX_7] << 24);
    if (fromNode != 0 && fromNode != 0xFFFFFFFF) {
      char idBuf[SZ_16];
      snprintf(idBuf, sizeof(idBuf), "!%08x", fromNode);
      String nodeId = String(idBuf);
      upsertLoraNode(nodeId, nodeId.substring(nodeId.length() - 4), "LoRa", NAN, NAN, NAN, rssi, snr);
    }
  }
}
  // Загрузка погоды и кода осадков с бесплатного Open-Meteo (строго HTTPS)
void fetchInternetWeather() {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  String url = "http://api.open-meteo.com/v1/forecast?latitude=" + String(state.curLat, 4) +
               "&longitude=" + String(state.curLon, 4) +
                              "&current=temperature_2m,relative_humidity_2m,surface_pressure,weather_code";

  http.begin(url);
  http.setTimeout(4000);
  int httpCode = http.GET();
  if (httpCode == 200) {
    String payload = http.getString();
    int curIdx = payload.indexOf("\"current\":");
    if (curIdx > 0) {
      String sub = payload.substring(curIdx);
      int tIdx = sub.indexOf("\"temperature_2m\":");
      int hIdx = sub.indexOf("\"relative_humidity_2m\":");
      int pIdx = sub.indexOf("\"surface_pressure\":");
      int wIdx = sub.indexOf("\"weather_code\":");
      if (tIdx > 0) state.netTemp = sub.substring(tIdx + 17).toFloat();
      if (hIdx > 0) state.netHum  = sub.substring(hIdx + 23).toFloat();
      if (pIdx > 0) {
        float hPa = sub.substring(pIdx + 19).toFloat();
        state.netPress = hPa * 0.750062f; // гПа -> мм рт. ст.
      }
      if (wIdx > 0) state.netWeatherCode = sub.substring(wIdx + 15).toInt();
      state.weatherOk = true;
    }
  }
  http.end();
}

void updateLoraAndWeather() {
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

  unsigned long tlmInterval = (cfg.loraRole == 2) ? 120000UL : ((cfg.loraRole == 3) ? 30000UL : 60000UL);
  static unsigned long lastTlmTxMs = 0;
  if (millis() - lastTlmTxMs >= tlmInterval) {
    lastTlmTxMs = millis();
    sendLoraTelemetry();
  }

  static unsigned long lastWeatherMs = 0;
  unsigned long retryInterval = state.weatherOk ? 600000UL : 20000UL;
  if (WiFi.status() == WL_CONNECTED && (millis() - lastWeatherMs >= retryInterval || lastWeatherMs == 0)) {
    lastWeatherMs = millis();
    fetchInternetWeather();
  }
}

#endif
