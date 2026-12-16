// ============================================================================
// !!!!! ВНИМАНИЕ ДЛЯ ОДНОЯДЕРНЫХ ПЛАТ (ESP32-C3 / C6 / S2 / SOLO):
//       Директива CONFIG_FREERTOS_UNICORE в setup() автоматически запускает
//       фоновую задачу bgWorkerTask на единственном ядре (tskNO_AFFINITY).
//       Для 2-ядерных (ESP32-S3, Classic) задача привязана к Core 0.
// ============================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_wps.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include "Config.h"
#include "Sensors.h"
#include "NTP_Clock.h"
#include "AI_Bridge.h"
#include "LoRa_Mesh.h"
#include "Weather.h"
#include "Display_UI.h"
#include "Web_Portal.h"

SystemConfig cfg;
SystemState state;
Preferences prefs;
BLEScan* pBleScan = nullptr;
static unsigned long lastBleScanMs = 0;
SemaphoreHandle_t i2cMutex = nullptr;

bool connectBestSavedWifi() {
  if (strlen(cfg.wifiSsid) > 0) saveWifiEntry(String(cfg.wifiSsid), String(cfg.wifiPass));
  String list = getSavedWifiRaw();
  if (list.length() == 0) return false;
  int n = WiFi.scanNetworks();
  String bestSsid = "", bestPass = ""; int bestRssi = -120;
  for (int i = 0; i < n; i++) {
    String s = WiFi.SSID(i); int r = WiFi.RSSI(i);
    int p = 0;
    while (p < (int)list.length()) {
      int nl = list.indexOf('\n', p);
      String ln = (nl >= 0) ? list.substring(p, nl) : list.substring(p);
      int tab = ln.indexOf('\t');
      if (tab > 0 && ln.substring(0, tab) == s && r > bestRssi) {
        bestRssi = r; bestSsid = s; bestPass = ln.substring(tab + 1);
      }
      if (nl < 0) break; else p = nl + 1;
    }
  }
  WiFi.scanDelete();
  if (bestSsid.length() == 0) { bestSsid = String(cfg.wifiSsid); bestPass = String(cfg.wifiPass); }
  if (bestSsid.length() == 0) return false;
  strlcpy(cfg.wifiSsid, bestSsid.c_str(), sizeof(cfg.wifiSsid));
  strlcpy(cfg.wifiPass, bestPass.c_str(), sizeof(cfg.wifiPass));
  WiFi.begin(bestSsid.c_str(), bestPass.c_str());
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 12000) delay(250);
  return (WiFi.status() == WL_CONNECTED);
}

void onWpsEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  if (event == ARDUINO_EVENT_WPS_ER_SUCCESS) {
    esp_wifi_wps_disable();
    WiFi.begin();
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 8000) delay(200);
    state.wpsActive = false;
    state.wpsFoundSsid = WiFi.SSID();
    state.wpsFoundPass = WiFi.psk();
    state.wpsStatus = "Успех! Пароль: " + state.wpsFoundPass;
    strlcpy(cfg.wifiSsid, state.wpsFoundSsid.c_str(), sizeof(cfg.wifiSsid));
    strlcpy(cfg.wifiPass, state.wpsFoundPass.c_str(), sizeof(cfg.wifiPass));
    saveConfig();
    state.ipAddress = WiFi.localIP().toString();
    addSysLog("WPS", "Подключено к " + state.wpsFoundSsid + " | Пароль: " + state.wpsFoundPass);
  } else if (event == ARDUINO_EVENT_WPS_ER_FAILED || event == ARDUINO_EVENT_WPS_ER_TIMEOUT) {
    esp_wifi_wps_disable();
    state.wpsActive = false;
    state.wpsStatus = "Таймаут / Ошибка WPS";
  }
}

void startWpsPbc() {
  WiFi.disconnect();
  WiFi.mode(WIFI_STA);
  WiFi.onEvent(onWpsEvent);
  esp_wps_config_t wpsCfg = WPS_CONFIG_INIT_DEFAULT(WPS_TYPE_PBC);
  if (esp_wifi_wps_enable(&wpsCfg) == ESP_OK && esp_wifi_wps_start(0) == ESP_OK) {
    state.wpsActive = true;
    state.wpsUntilMs = millis() + 120000UL;
    state.wpsStatus = "Нажмите кнопку WPS на роутере (2 мин)...";
    addSysLog("WPS", "Запущен поиск WPS PBC на 120 сек");
  } else {
    state.wpsStatus = "Ошибка запуска WPS";
  }
}

void setupWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  if (cfg.wifiLongRange) esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B);
  wifi_power_t pwr = WIFI_POWER_19_5dBm;
  if (cfg.wifiTxPower == 1) pwr = WIFI_POWER_15dBm;
  else if (cfg.wifiTxPower == 2) pwr = WIFI_POWER_11dBm;
  else if (cfg.wifiTxPower == 3) pwr = WIFI_POWER_8_5dBm;
  WiFi.setTxPower(pwr);
  bool staOk = connectBestSavedWifi();
  String apName = (strlen(cfg.apSsid) > 0) ? String(cfg.apSsid) : String("Meshtastic-ZLA");
  if (staOk && !cfg.guestPortalEnabled) {
    state.ipAddress = WiFi.localIP().toString();
    addSysLog("WIFI", "STA (" + String(cfg.wifiSsid) + "): " + state.ipAddress);
  } else {
    WiFi.mode(staOk ? WIFI_AP_STA : WIFI_AP);
    WiFi.softAPConfig(IPAddress(10, 1, 1, 1), IPAddress(10, 1, 1, 1), IPAddress(255, 255, 255, 0));
    if (cfg.guestPortalEnabled) WiFi.softAP(apName.c_str());
    else WiFi.softAP(apName.c_str(), cfg.apPass);
    state.ipAddress = staOk ? (WiFi.localIP().toString() + " + AP") : "10.1.1.1 (AP)";
    addSysLog("WIFI", "Поднята AP [" + apName + "]: " + state.ipAddress);
  }
}
#define NUS_SRV_UUID "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define NUS_RX_UUID  "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
#define NUS_TX_UUID  "6e400003-b5a3-f393-e0a9-e50e24dcca9e"
BLEServer* pBleSrv = nullptr;
BLECharacteristic* pBleTxChar = nullptr;

void processStationCmd(String line) {
  line.trim();
  if (line.length() == 0) return;
  if (line.startsWith("wifi ")) {
    int sp = line.indexOf(' ', 5);
    if (sp > 5) {
      String ssid = line.substring(5, sp), pass = line.substring(sp + 1);
      ssid.trim(); pass.trim();
      strlcpy(cfg.wifiSsid, ssid.c_str(), sizeof(cfg.wifiSsid));
      strlcpy(cfg.wifiPass, pass.c_str(), sizeof(cfg.wifiPass));
      cfg.radio24Mode = 0; saveConfig(); delay(200); ESP.restart();
    }
  } else if (line.startsWith("mode ")) {
    uint8_t m = line.substring(5).toInt();
    cfg.radio24Mode = (m <= 2) ? m : 0;
    saveConfig(); delay(200); ESP.restart();
  } else if (line == "scan") { triggerNodeScan(); }
  else if (line == "next") { state.nextSlideRequested = true; }
  else if (line == "wake") { triggerJarvisWake(); }
  else if (line == "r1") { setRelayState(1, !state.relay1State); }
  else if (line == "r2") { setRelayState(2, !state.relay2State); }
  else if (line.startsWith("tmr ")) { uint32_t s = line.substring(4).toInt(); if (s > 0) startTimerSec(s); else stopTimer(); }
  else if (line.startsWith("chat ")) { String m = line.substring(5); m.trim(); if (m.length() > 0) { addChatMessage("ВЫ(BLE)", m, false); sendLoraTextMessage(m, "broadcast"); } }
  else if (line.startsWith("dm ")) { int sp = line.indexOf(' ', 3); if (sp > 3) { String to = line.substring(3, sp), m = line.substring(sp + 1); m.trim(); if (m.length() > 0) { addChatMessage("ВЫ->" + to, m, false); sendLoraTextMessage(m, to); } } }
  else if (line.startsWith("br ")) { uint8_t b = constrain(line.substring(3).toInt(), 5, 255); cfg.internalOledBrightness = b; cfg.extDispBrightness = b; state.brightnessDirty = true; saveConfig(); }
  else if (line == "inv") { cfg.invertDisplay = !cfg.invertDisplay; saveConfig(); }
  else if (line == "car") { cfg.manualCarousel = !cfg.manualCarousel; saveConfig(); }
  else if (line == "alm") { cfg.alarmEnabled = !cfg.alarmEnabled; saveConfig(); }
  else if (line == "clrlog") { state.sysLogs.clear(); rtcSavedLogCnt = 0; prefs.begin("mesh_ai_hub", false); prefs.remove("l_logs"); prefs.end(); }
  else if (line == "reboot") { delay(200); ESP.restart(); }
}
class NusSrvCb : public BLEServerCallbacks {
  void onConnect(BLEServer* s) {}
  void onDisconnect(BLEServer* s) { s->getAdvertising()->start(); }
};

class NusRxCb : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) { processStationCmd(String(c->getValue().c_str())); }
};
void setupBleScanner() {
  String bleName = "Mesh_" + String(cfg.nodeShortName);
  BLEDevice::init(bleName.c_str());
  BLEDevice::setMTU(185);
  String mac = String(BLEDevice::getAddress().toString().c_str());
  mac.toUpperCase();
  state.ipAddress = mac;
  pBleSrv = BLEDevice::createServer();
  pBleSrv->setCallbacks(new NusSrvCb());
  BLEService* pNus = pBleSrv->createService(NUS_SRV_UUID);

  pBleTxChar = pNus->createCharacteristic(NUS_TX_UUID, BLECharacteristic::PROPERTY_NOTIFY);
  pBleTxChar->addDescriptor(new BLE2902());
  BLECharacteristic* pRx = pNus->createCharacteristic(NUS_RX_UUID, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  pRx->setCallbacks(new NusRxCb());
  pNus->start();
  BLEAdvertising* pAdv = BLEDevice::getAdvertising();
  pAdv->addServiceUUID(NUS_SRV_UUID);
  pAdv->start();
  pBleScan = BLEDevice::getScan();
  pBleScan->setActiveScan(false);
  pBleScan->setInterval(100);
  pBleScan->setWindow(80);
  addSysLog("BLE", "BLE UART + Сканер запущен, MAC: " + mac);
}

void sendBleLine(const String &line) {
  if (pBleSrv == nullptr || pBleSrv->getConnectedCount() == 0 || pBleTxChar == nullptr) return;
  String out = line + "\n";
  for (size_t pos = 0; pos < out.length(); pos += 20) {
    size_t chunk = min((size_t)20, out.length() - pos);
    pBleTxChar->setValue((uint8_t*)(out.c_str() + pos), chunk);
    pBleTxChar->notify();
    delay(10);
  }
}

void updateBleScanner() {
  if (cfg.radio24Mode != 1 || pBleScan == nullptr) return;
  bool bleConn = (pBleSrv != nullptr && pBleSrv->getConnectedCount() > 0);
  if (bleConn && pBleTxChar != nullptr && (millis() - lastBleScanMs >= 2500UL)) {
    lastBleScanMs = millis();
    time_t loc = getActiveLocalTime();
    String hExt = (isnan(state.homeHum) ? "--" : String(state.homeHum, 0) + "%") + " " + fmtPress(state.homePress);
    String nExt = (isnan(state.netHum) ? "--" : String(state.netHum, 0) + "%") + " " + fmtPress(state.netPress);
    String st = "{\"tp\":\"st\",\"t\":\"" + formatTimeHMS(loc) + "\",\"sat\":" + String(state.gpsSats) +
                ",\"acc\":\"" + fmtDist(state.accuracyMeters) + "\",\"in\":\"" + fmtTemp(state.homeTemp) +
                "\",\"ine\":\"" + hExt + "\",\"out\":\"" + fmtTemp(state.netTemp) + "\",\"oute\":\"" + nExt +
                "\",\"r1\":" + String(state.relay1State ? 1 : 0) + ",\"r2\":" + String(state.relay2State ? 1 : 0) +
                ",\"tmr\":" + String(state.timerRunning ? state.timerRemainingSec : 0) +
                ",\"lrx\":" + String(state.loraRxCount) + ",\"ltx\":" + String(state.loraTxCount) + "}";
    sendBleLine(st);
    int nLim = min((int)state.loraNodes.size(), 8);
    for (int i = 0; i < nLim; i++) {
      const LoraNodeData &n = state.loraNodes.at(i);
      String nd = "{\"tp\":\"nd\",\"i\":" + String(i) + ",\"id\":\"" + n.id + "\",\"nm\":\"" + n.shortName +
                  "\",\"v\":\"" + n.via + "\",\"t\":\"" + fmtTemp(n.temp) + "\",\"h\":\"" +
                  (isnan(n.hum) ? "--" : String(n.hum, 0) + "%") + "\",\"rs\":" + String(n.rssi) + "}";
      sendBleLine(nd);
    }
    int cStart = max(0, (int)state.chatHistory.size() - 6);
    for (int i = cStart; i < (int)state.chatHistory.size(); i++) {
      const ChatMessage &m = state.chatHistory.at(i);
      String txt = m.text; txt.replace("\\", "/"); txt.replace("\"", "'"); txt.replace("\n", " "); txt.replace("\r", "");
      sendBleLine("{\"tp\":\"ch\",\"i\":" + String(i) + ",\"tm\":\"" + m.timeStr + "\",\"s\":\"" + m.sender + "\",\"m\":\"" + txt + "\"}");
      delay(12);
    }
    static size_t bleLogIdx = 0;
    if (!state.sysLogs.empty()) {
      if (bleLogIdx >= state.sysLogs.size()) bleLogIdx = 0;
      String lg = state.sysLogs.at(bleLogIdx);
      lg.replace("\\", "/"); lg.replace("\"", "'"); lg.replace("\r", ""); lg.replace("\n", " | ");
      sendBleLine("{\"tp\":\"lg\",\"i\":" + String(bleLogIdx) + ",\"v\":\"" + lg + "\"}");
      bleLogIdx++;
    }
    return;
  }
  if (bleConn || (millis() - lastBleScanMs < 20000UL)) return;
  lastBleScanMs = millis();
  BLEScanResults* res = pBleScan->start(1, false);
  if (res) {
    for (int i = 0; i < res->getCount(); i++) {
      BLEAdvertisedDevice dev = res->getDevice(i);
      String mac = dev.getAddress().toString().c_str();
      mac.toUpperCase();
      String devName = dev.haveName() ? String(dev.getName().c_str()) : "";
      bool isKnown = (String(cfg.savedLoraIds).indexOf(mac) >= 0) || devName.startsWith("SENS_");
      const uint8_t* md = (const uint8_t*)dev.getManufacturerData().c_str();
      size_t mdLen = dev.getManufacturerData().length();
      if (!isKnown && mdLen >= 14 && md[IDX_0] == 0xFF && md[IDX_1] == 0xFF) isKnown = true;
      if (!isKnown) continue;
      float t = NAN, h = NAN, p = NAN, w = NAN, l = NAN, liq = NAN;
      if (mdLen >= 14 && md[IDX_0] == 0xFF && md[IDX_1] == 0xFF) {
        int16_t rawT = (int16_t)(md[IDX_2] | (md[IDX_3] << 8));
        uint16_t rawH = (uint16_t)(md[IDX_4] | (md[IDX_5] << 8));
        uint16_t rawP = (uint16_t)(md[IDX_6] | (md[IDX_7] << 8));
        uint16_t rawW = (uint16_t)(md[IDX_8] | (md[IDX_8 + 1] << 8));
        uint16_t rawL = (uint16_t)(md[IDX_8 + 2] | (md[IDX_8 + 3] << 8));
        uint16_t rawQ = (uint16_t)(md[IDX_12] | (md[IDX_12 + 1] << 8));
        if (rawT != -32768) t = rawT / 10.0f;
        if (rawH != 0xFFFF) h = rawH / 10.0f;
        if (rawP != 0xFFFF) p = rawP / 10.0f;
        if (rawW != 0xFFFF) w = rawW / 10.0f;
        if (rawL != 0xFFFF) l = (float)rawL;
        if (rawQ != 0xFFFF) liq = rawQ / 10.0f;
      }
      upsertLoraNode(mac, devName.length() > 0 ? devName : "BLE", "BLE", t, h, p, dev.getRSSI(), 0.0f, "", false, w, l, liq);
    }
    pBleScan->clearResults();
  }
  BLEDevice::startAdvertising();
}
void handleUsbSerialCommands() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;
  if (line == "ip") Serial.println("[USB] IP/MAC: " + state.ipAddress);
  else processStationCmd(line);
}
void bgWorkerTask(void* pvParameters) {
  for (;;) {
    if (cfg.radio24Mode == 1) updateBleScanner();
    if (i2cMutex != nullptr) xSemaphoreTake(i2cMutex, portMAX_DELAY);
    updateSensorsAndGps();
    if (i2cMutex != nullptr) xSemaphoreGive(i2cMutex);
    updateNtpAndClock();
    updateLoraMesh();
    if (cfg.radio24Mode == 0) {
      updateInternetWeather();
      updateKoboldAiName();
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
void setup() {
  Serial.begin(115200); delay(300);
  i2cMutex = xSemaphoreCreateMutex();
  loadConfig();
  syncSavedLoraIds();
  restoreClockOnBoot();
  prefs.begin("mesh_ai_hub", true);
  String savedLogs = prefs.getString("l_logs", "");
  prefs.end();
  if (savedLogs.length() > 0) {
    int p = 0;
    while (p < (int)savedLogs.length()) {
      int nl = savedLogs.indexOf('\n', p);
      String ln = (nl >= 0) ? savedLogs.substring(p, nl) : savedLogs.substring(p);
      if (ln.length() > 0) state.sysLogs.push_back(ln);
      if (nl < 0) break; else p = nl + 1;
    }
  } else {
    for (uint8_t i = 0; i < rtcSavedLogCnt && i < 14; i++) state.sysLogs.push_back(String(rtcSavedLogs[i]));
  }
  if (cfg.radio24Mode == 1) setupBleScanner();
  else if (cfg.radio24Mode == 2) { WiFi.mode(WIFI_OFF); btStop(); state.ipAddress = "2.4G OFF"; addSysLog("2.4G", "Тихий режим: Wi-Fi и BLE выключены"); }
  else setupWifi();
  initSensorsAndGps();
  if (cfg.radio24Mode == 0) {
    initNtpService();
    if (WiFi.status() == WL_CONNECTED) syncInternetNtp();
  }
  initLoraModule();
  if (cfg.deepSleepEnabled && cfg.loraEnabled) {
    RTC_DATA_ATTR static uint16_t dsWakeCnt = 0;
    if (dsWakeCnt % 12 == 0) { sendMeshtasticNodeInfo(false); delay(150); }
    dsWakeCnt++;
    sendMeshtasticTelemetry(true, 0xFFFFFFFF, 0); delay(150);
    sendMeshtasticTelemetry(false, 0xFFFFFFFF, 0); delay(150);
    if (radio != nullptr) radio->sleep();
    uint64_t sleepUs = (uint64_t)max((uint16_t)30, cfg.deepSleepSec) * 1000000ULL;
    esp_sleep_enable_timer_wakeup(sleepUs);
    esp_deep_sleep_start();
  }
  initDisplays();
  if (cfg.radio24Mode == 0) initWebServer();
  xTaskCreatePinnedToCore(bgWorkerTask, "bgWorker", 12288, NULL, 1, NULL, 0);
}
void loop() {
  static bool lowBatSaved = false;
  if (state.batPct >= 0 && !state.usbPresent) {
    if (state.batVolts > 0.5f && state.batVolts < 3.35f && !lowBatSaved) {
      lowBatSaved = true;
      preserveClockNow(true);
    } else if (state.batVolts > 3.55f) {
      lowBatSaved = false;
    }
  }
  if (state.rebootRequested || (state.rebootAtMs > 0 && millis() >= state.rebootAtMs)) {
    state.rebootRequested = false; state.rebootAtMs = 0;
    preserveClockNow(false);
    delay(250); ESP.restart();
  }
  static unsigned long lastRoamMs = 0, weakSinceMs = 0;
  if (cfg.radio24Mode == 0 && !state.wpsActive && (millis() - lastRoamMs >= 15000UL)) {
    lastRoamMs = millis();
    if (WiFi.status() != WL_CONNECTED) { if (connectBestSavedWifi()) state.ipAddress = WiFi.localIP().toString(); }
    else if (WiFi.RSSI() < -82) {
      if (weakSinceMs == 0) weakSinceMs = millis();
      else if (millis() - weakSinceMs > 30000UL) { weakSinceMs = 0; if (connectBestSavedWifi()) state.ipAddress = WiFi.localIP().toString(); }
    } else weakSinceMs = 0;
  }
  if (state.wpsActive && millis() >= state.wpsUntilMs) { esp_wifi_wps_disable(); state.wpsActive = false; state.wpsStatus = "Время WPS истекло"; }
  handleUsbSerialCommands();
  if (cfg.radio24Mode == 0) handleWebServer();
  updateDisplays(); delay(2);
}

