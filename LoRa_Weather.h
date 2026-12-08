#ifndef LORA_WEATHER_H
#define LORA_WEATHER_H

#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <RadioLib.h>
#include "Config.h"
#include "Sensors_NTP.h"

SPIClass loraSPI(HSPI);
Module* loraMod = nullptr;
SX1262* radio = nullptr;

volatile bool loraPacketReceived = false;
bool loraInitialized = false;
unsigned long lastWeatherFetchMs = 0;
unsigned long lastTelemetryTxMs = 0;

#if defined(ESP8266) || defined(ESP32)
ICACHE_RAM_ATTR
#endif
void onLoraDio1Rise() {
  loraPacketReceived = true;
}

// Загрузка выбранных ID узлов из строки cfg.savedLoraIds
void syncSelectedLoraNodes() {
  String saved = "," + String(cfg.savedLoraIds) + ",";
  for (size_t i = 0; i < state.loraNodes.size(); i++) {
    String token = "," + state.loraNodes[i].id + ",";
    state.loraNodes[i].selectedForScreen = (saved.indexOf(token) >= 0);
  }
}

// Сохранение выбранных ID узлов в строку cfg.savedLoraIds
void updateSavedLoraIdsString() {
  String res = "";
  for (size_t i = 0; i < state.loraNodes.size(); i++) {
    if (state.loraNodes[i].selectedForScreen) {
      if (res.length() > 0) res += ",";
      res += state.loraNodes[i].id;
    }
  }
  strlcpy(cfg.savedLoraIds, res.c_str(), sizeof(cfg.savedLoraIds));
}

bool initLoraModule() {
  if (!cfg.loraEnabled) {
    loraInitialized = false;
    return false;
  }

  loraSPI.begin(cfg.loraSckPin, cfg.loraMisoPin, cfg.loraMosiPin, cfg.loraCsPin);
  loraMod = new Module(cfg.loraCsPin, cfg.loraDio1Pin, cfg.loraRstPin, cfg.loraBusyPin, loraSPI);
  radio = new SX1262(loraMod);

  // Настройка TCXO 1.6V для Heltec V3/V4 (RadioLib v7+ API)
  radio->tcxoVoltage = RadioLibTCXOVoltage_t::Voltage1V6;

  ConfigLoRa_t loraCfg;
  loraCfg.frequency       = (uint32_t)(cfg.loraFreq * 1000000.0f); // Перевод МГц в Гц
  loraCfg.bandwidth       = RADIOLIB_UNIT_KILO(125);
  loraCfg.spreadingFactor = 9;
  loraCfg.codingRate      = 7;
  loraCfg.syncWord        = 0x12;
  loraCfg.power           = 22;
  loraCfg.preambleLength  = 8;

  int stateCode = radio->begin(loraCfg);
  if (stateCode == RADIOLIB_ERR_NONE) {
    radio->setDio1Action(onLoraDio1Rise);
    radio->startReceive();
    loraInitialized = true;
    Serial.println("[LORA] SX1262 initialized at " + String(cfg.loraFreq, 3) + " MHz");
    return true;
  } else {
    loraInitialized = false;
    Serial.println("[LORA] Init failed, code: " + String(stateCode));
    return false;
  }
}

// Отправка пакета по LoRa
bool sendLoraRaw(const String& payload) {
  if (!loraInitialized || !radio) return false;
  radio->standby();
  int res = radio->transmit(payload.c_str());
  radio->startReceive();
  if (res == RADIOLIB_ERR_NONE) {
    state.loraTxCount++;
    return true;
  }
  return false;
}

// Отправка собственной телеметрии в эфир
void broadcastOwnTelemetry() {
  if (!loraInitialized) return;
  uint64_t chipId = ESP.getEfuseMac();
  char idBuf[12];
  snprintf(idBuf, sizeof(idBuf), "!%08x", (uint32_t)(chipId & 0xFFFFFFFF));

  String pkt = "TLM|" + String(idBuf) + "|" + String(cfg.nodeShortName) + "|";
  pkt += isnan(state.homeTemp) ? "nan" : String(state.homeTemp, 1);
  pkt += "|";
  pkt += isnan(state.homeHum) ? "nan" : String(state.homeHum, 0);
  pkt += "|";
  pkt += isnan(state.homePress) ? "nan" : String(state.homePress, 0);

  sendLoraRaw(pkt);
}

// Отправка текстового сообщения в LoRa-чат
void sendLoraChatMessage(const String& text) {
  if (text.length() == 0) return;
  uint64_t chipId = ESP.getEfuseMac();
  char idBuf[12];
  snprintf(idBuf, sizeof(idBuf), "!%08x", (uint32_t)(chipId & 0xFFFFFFFF));

  String cleanText = text;
  cleanText.replace("|", "/");
  cleanText.replace("\n", " ");

  String pkt = "MSG|" + String(idBuf) + "|" + String(cfg.nodeShortName) + "|" + cleanText;
  sendLoraRaw(pkt);

  // Добавляем в локальную историю чата
  ChatMessage msg;
  msg.sender = String(cfg.nodeShortName);
  msg.text = cleanText;
  msg.timeStr = formatTimeHM(getActiveLocalTime());
  msg.isIncomingLora = false;
  state.chatHistory.push_back(msg);
  if (state.chatHistory.size() > 20) state.chatHistory.erase(state.chatHistory.begin());
}

// Пересылка сообщения или запроса на ПК (KoboldCpp / Голосовой мост)
void forwardTextToPcGateway(const String& sender, const String& text, bool isChatPrompt) {
  if (!cfg.aiGatewayEnabled || WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  if (isChatPrompt) {
    // Запрос напрямую к API KoboldCpp на ПК
    String url = "http://" + String(cfg.pcHostIp) + ":" + String(cfg.koboldPort) + "/api/v1/generate";
    http.begin(url);
    http.setTimeout(8000);
    http.addHeader("Content-Type", "application/json");

    String escaped = text;
    escaped.replace("\"", "'");
    escaped.replace("\n", " ");

    String body = "{\"prompt\":\"User: " + escaped + "\\nJarvis:\",\"max_length\":120,\"temperature\":0.7}";
    int code = http.POST(body);
    if (code == 200) {
      state.pcOnline = true;
      String resp = http.getString();
      int idx = resp.indexOf("\"text\":\"");
      if (idx >= 0) {
        idx += 8;
        int endIdx = resp.indexOf("\"", idx);
        if (endIdx > idx) {
          String aiReply = resp.substring(idx, endIdx);
          aiReply.replace("\\n", " ");
          aiReply.trim();
          if (aiReply.length() > 0) {
            state.facePhraseRuntime = aiReply.substring(0, 64);
            ChatMessage m;
            m.sender = "AI";
            m.text = aiReply;
            m.timeStr = formatTimeHM(getActiveLocalTime());
            m.isIncomingLora = false;
            state.chatHistory.push_back(m);
            if (state.chatHistory.size() > 20) state.chatHistory.erase(state.chatHistory.begin());
            state.newChatAlert = true;
          }
        }
      }
    } else {
      state.pcOnline = false;
    }
    http.end();
  } else if (cfg.forwardLoraToVoice) {
    // Отправка входящего LoRa-уведомления на локальный мост озвучки ПК
    String url = "http://" + String(cfg.pcHostIp) + ":" + String(cfg.bridgePort) + "/lora_notify";
    http.begin(url);
    http.setTimeout(2500);
    http.addHeader("Content-Type", "application/json");

    String escaped = text;
    escaped.replace("\"", "'");
    String body = "{\"sender\":\"" + sender + "\",\"text\":\"" + escaped + "\"}";
    int code = http.POST(body);
    state.pcOnline = (code > 0);
    http.end();
  }
}

// Разбор входящего LoRa-пакета
void parseIncomingLoraPacket(const String& raw, int rssi, float snr) {
  state.loraRxCount++;

  // Формат телеметрии: TLM|!id|NAME|temp|hum|press
  if (raw.startsWith("TLM|")) {
    int p1 = raw.indexOf('|', 4);
    int p2 = raw.indexOf('|', p1 + 1);
    int p3 = raw.indexOf('|', p2 + 1);
    int p4 = raw.indexOf('|', p3 + 1);
    if (p1 > 0 && p2 > p1 && p3 > p2 && p4 > p3) {
      String id   = raw.substring(4, p1);
      String name = raw.substring(p1 + 1, p2);
      String sT   = raw.substring(p2 + 1, p3);
      String sH   = raw.substring(p3 + 1, p4);
      String sP   = raw.substring(p4 + 1);

      float t = (sT == "nan") ? NAN : sT.toFloat();
      float h = (sH == "nan") ? NAN : sH.toFloat();
      float p = (sP == "nan") ? NAN : sP.toFloat();

      bool found = false;
      for (size_t i = 0; i < state.loraNodes.size(); i++) {
        if (state.loraNodes[i].id == id) {
          state.loraNodes[i].shortName = name;
          state.loraNodes[i].temp = t;
          state.loraNodes[i].hum = h;
          state.loraNodes[i].press = p;
          state.loraNodes[i].rssi = rssi;
          state.loraNodes[i].snr = snr;
          state.loraNodes[i].lastSeen = millis();
          found = true;
          break;
        }
      }
      if (!found) {
        LoraNodeData node;
        node.id = id;
        node.shortName = name;
        node.temp = t;
        node.hum = h;
        node.press = p;
        node.rssi = rssi;
        node.snr = snr;
        node.lastSeen = millis();
        String saved = "," + String(cfg.savedLoraIds) + ",";
        node.selectedForScreen = (saved.indexOf("," + id + ",") >= 0);
        state.loraNodes.push_back(node);
      }
    }
  }
  // Формат сообщения: MSG|!id|NAME|text
  else if (raw.startsWith("MSG|")) {
    int p1 = raw.indexOf('|', 4);
    int p2 = raw.indexOf('|', p1 + 1);
    if (p1 > 0 && p2 > p1) {
      String name = raw.substring(p1 + 1, p2);
      String text = raw.substring(p2 + 1);

      ChatMessage msg;
      msg.sender = name;
      msg.text = text;
      msg.timeStr = formatTimeHM(getActiveLocalTime());
      msg.isIncomingLora = true;
      state.chatHistory.push_back(msg);
      if (state.chatHistory.size() > 20) state.chatHistory.erase(state.chatHistory.begin());
      state.newChatAlert = true;

      forwardTextToPcGateway(name, text, false);
    }
  }
}

// Запрос погоды из интернета (Open-Meteo)
void fetchInternetWeather() {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  String url = "http://api.open-meteo.com/v1/forecast?latitude=" + String(state.curLat, 4) +
               "&longitude=" + String(state.curLon, 4) +
               "&current=temperature_2m,relative_humidity_2m,surface_pressure";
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
      if (tIdx > 0) state.netTemp = sub.substring(tIdx + 17).toFloat();
      if (hIdx > 0) state.netHum  = sub.substring(hIdx + 23).toFloat();
      if (pIdx > 0) {
        float hPa = sub.substring(pIdx + 19).toFloat();
        state.netPress = hPa * 0.750062f; // гПа -> мм рт. ст.
      }
      state.weatherOk = true;
    }
  }
  http.end();
}

void updateLoraAndWeather() {
  unsigned long nowMs = millis();

  // Проверка принятых LoRa-пакетов
  if (loraInitialized && loraPacketReceived) {
    loraPacketReceived = false;
    String str;
    int stateCode = radio->readData(str);
    if (stateCode == RADIOLIB_ERR_NONE && str.length() > 0) {
      parseIncomingLoraPacket(str, radio->getRSSI(), radio->getSNR());
    }
    radio->startReceive();
  }

  // Периодическая отправка своей телеметрии раз в 60 секунд
  if (loraInitialized && (nowMs - lastTelemetryTxMs >= 60000 || lastTelemetryTxMs == 0)) {
    lastTelemetryTxMs = nowMs;
    broadcastOwnTelemetry();
  }

  // Обновление погоды из сети раз в 10 минут (и сразу после подключения Wi-Fi)
  if (WiFi.status() == WL_CONNECTED && (nowMs - lastWeatherFetchMs >= 600000 || lastWeatherFetchMs == 0)) {
    lastWeatherFetchMs = nowMs;
    fetchInternetWeather();
  }
}

#endif
