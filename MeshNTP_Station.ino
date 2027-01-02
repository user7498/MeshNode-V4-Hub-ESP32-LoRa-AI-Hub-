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
  WiFi.disconnect(false);
  delay(100);
  WiFi.begin(bestSsid.c_str(), bestPass.c_str());
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(250);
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

void startManualApMode() {
  WiFi.persistent(false);
  WiFi.disconnect(false);
  WiFi.mode(WIFI_AP_STA);
  delay(100);
  String apName = (strlen(cfg.apSsid) > 0) ? String(cfg.apSsid) : ("Mesh_" + String(cfg.nodeShortName));
  if (cfg.guestPortalEnabled) {
    WiFi.softAPConfig(IPAddress(10, 1, 1, 1), IPAddress(10, 1, 1, 1), IPAddress(255, 255, 255, 0));
    WiFi.softAP(apName.c_str());
  } else {
    WiFi.softAP(apName.c_str(), (strlen(cfg.apPass) >= 8) ? cfg.apPass : "12345678");
  }
  state.ipAddress = WiFi.softAPIP().toString() + " (AP)";
  addSysLog("WIFI", "Ручной запуск AP [" + apName + "]: " + state.ipAddress);
}

void setupWifi() {
  if (!state.hasHwWifi) { state.ipAddress = "NO HW WIFI"; return; }
  WiFi.persistent(false);
  if (cfg.cleanBootMode && strlen(cfg.wifiSsid) == 0) {
    WiFi.mode(WIFI_AP);
    delay(100);
    String setupAp = "Mesh_Setup_" + String(cfg.nodeShortName);
    WiFi.softAP(setupAp.c_str());
    state.ipAddress = WiFi.softAPIP().toString() + " (Setup)";
    addSysLog("WIFI", "Чистый старт AP [" + setupAp + "]: " + state.ipAddress);
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
  delay(100);
  if (cfg.wifiLongRange) esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B);
  bool staOk = connectBestSavedWifi();
  wifi_power_t pwr = WIFI_POWER_19_5dBm;
  if (cfg.wifiTxPower == 1) pwr = WIFI_POWER_15dBm;
  else if (cfg.wifiTxPower == 2) pwr = WIFI_POWER_11dBm;
  else if (cfg.wifiTxPower == 3) pwr = WIFI_POWER_8_5dBm;
  WiFi.setTxPower(pwr);
  String apName = (strlen(cfg.apSsid) > 0) ? String(cfg.apSsid) : ("Mesh_" + String(cfg.nodeShortName));
  if (staOk && !cfg.guestPortalEnabled) {
    state.ipAddress = WiFi.localIP().toString();
    addSysLog("WIFI", "STA (" + String(cfg.wifiSsid) + "): " + state.ipAddress);
  } else {
    WiFi.mode(staOk ? WIFI_AP_STA : WIFI_AP);
    delay(100);
    if (cfg.guestPortalEnabled) {
      WiFi.softAPConfig(IPAddress(10, 1, 1, 1), IPAddress(10, 1, 1, 1), IPAddress(255, 255, 255, 0));
      WiFi.softAP(apName.c_str());
    } else {
      WiFi.softAP(apName.c_str(), (strlen(cfg.apPass) >= 8) ? cfg.apPass : "12345678");
    }
    state.ipAddress = staOk ? (WiFi.localIP().toString() + " + AP") : (WiFi.softAPIP().toString() + " (AP)");
    addSysLog("WIFI", "Поднята AP [" + apName + "]: " + state.ipAddress);
  }
}

#define NUS_SRV_UUID "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define NUS_RX_UUID  "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
#define NUS_TX_UUID  "6e400003-b5a3-f393-e0a9-e50e24dcca9e"
BLEServer* pBleSrv = nullptr;
BLECharacteristic* pBleTxChar = nullptr;

void switchCleanBootRadio() {
  uint8_t nextM = (cfg.radio24Mode == 0) ? 1 : 0;
  if (nextM == 0 && !state.hasHwWifi) nextM = 1;
  if (nextM == 1 && !state.hasHwBle) nextM = 0;
  cfg.radio24Mode = nextM;
  cfg.cleanSelIdx = nextM;
  saveConfig();
  addSysLog("CLEAN", String("Переключение канала: ") + (nextM == 0 ? "Wi-Fi AP" : "BLE"));
  delay(200);
  ESP.restart();
}

void applySerialCleanBoot() {
  prefs.begin("mesh_ai_hub", false); prefs.clear(); prefs.end();
  fs::FS* fs = getFlashFs();
  if (fs && fs->exists("/config/config.bak")) fs->remove("/config/config.bak");
  memset(&cfg, 0, sizeof(SystemConfig));
  detectChipCaps();
#if CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32C6 || CONFIG_IDF_TARGET_ESP32H2
  cfg.btnPin = 9;
#else
  cfg.btnPin = 0;
#endif
  cfg.cleanBootMode = true;
  cfg.cleanSelIdx = state.hasHwWifi ? 0 : 1;
  cfg.radio24Mode = state.hasHwWifi ? 0 : (state.hasHwBle ? 1 : 2);
  strlcpy(cfg.apSsid, "Meshtastic-District", sizeof(cfg.apSsid));
  strlcpy(cfg.apPass, "12345678", sizeof(cfg.apPass));
  strlcpy(cfg.ntpPool, "ru.pool.ntp.org, ntp.ix.ru, pool.ntp.org", sizeof(cfg.ntpPool));
  cfg.gmtOffsetSec = 18000; cfg.ntpServerEnabled = true; cfg.wifiTxPower = 1;
  cfg.loraFreq = 869.075f; cfg.loraBw = 250.0f; cfg.loraSf = 11; cfg.loraCr = 5;
  cfg.loraHopLimit = 3; cfg.loraBeaconSec = 3600; cfg.loraPosSec = 3600; cfg.loraTelMin = 30;
  cfg.ipAutoPollEnabled = true; cfg.ipAutoPollMin = 4;
  cfg.internalOledBrightness = 200; cfg.ledNormPct = 60; cfg.ledErrPct = 88; cfg.nightDimPct = 35;
  cfg.audioVolPct = 75; cfg.volAlarmPct = 90; cfg.volSysPct = 70; cfg.volAiPct = 80; cfg.volMusicPct = 75;
  cfg.faceScreenEnabled = true; cfg.clockScreenEnabled = true; cfg.statusScreenEnabled = true; cfg.ntpScreenEnabled = true;
  saveConfig();
  Serial.println("[USB] Выполнен ЧИСТЫЙ СТАРТ (все пины = 0). Перезагрузка...");
  delay(300); ESP.restart();
}

void applySerialBoardPreset(String p) {
  p.trim(); p.toLowerCase();
  if (p == "zero" || p == "clean") { applySerialCleanBoot(); return; }
  if (p == "v43" || p == "v42") {
    cfg.loraCsPin = 8; cfg.loraDio1Pin = 14; cfg.loraRstPin = 12; cfg.loraBusyPin = 13;
    cfg.loraSckPin = 9; cfg.loraMisoPin = 11; cfg.loraMosiPin = 10;
    cfg.loraFemPwrPin = 7; cfg.loraFemCsdPin = 2; cfg.loraFemRxPin = 5; cfg.loraFemTxPin = (p == "v42" ? 46 : 0); cfg.loraVextPin = 36;
    cfg.sensorSdaPin = 17; cfg.sensorSclPin = 18; cfg.intOledSda = 17; cfg.intOledScl = 18; cfg.intOledRst = 21;
    cfg.extDispBus = 2; cfg.extDispChip = 2; cfg.extDispW = 240; cfg.extDispH = 320;
    cfg.extDispSdaMosi = 45; cfg.extDispSclSclk = 47; cfg.extDispCs = 48; cfg.extDispDc = 15; cfg.extDispRst = 16; cfg.extDispBl = 6;
    cfg.gpsPwrPin = 34; cfg.gpsRxPin = 42; cfg.gpsTxPin = 41; cfg.batAdcPin = 1; cfg.batDivMult = 4.90f; cfg.launcherBtnPin = 33;
    cfg.pca9685Enabled = true; cfg.mcp23017Enabled = false;
    cfg.ledLoraPin = 100; cfg.ledMqttPin = 101; cfg.ledWifiPin = 102; cfg.ledBlePin = 103; cfg.ledGpsPin = 104; cfg.ledUsbPin = 105;
    cfg.ledChgPin = 106; cfg.ledBatPin = 107; cfg.ledAlarmPin = 108; cfg.ledTimerPin = 109; cfg.ledAiPin = 110; cfg.ledNetPin = 111;
    cfg.rgbMode = 1; cfg.rgbRPin = 112; cfg.rgbGPin = 113; cfg.rgbBPin = 114;
    cfg.loraEnabled = true; cfg.loraTxEnabled = true; cfg.mqttEnabled = true; cfg.gpsEnabled = true; cfg.internalOledEnabled = true;
    cfg.enabledModulesMask = 63;
  } else if (p == "v3") {
    cfg.loraCsPin = 8; cfg.loraDio1Pin = 14; cfg.loraRstPin = 12; cfg.loraBusyPin = 13;
    cfg.loraSckPin = 9; cfg.loraMisoPin = 11; cfg.loraMosiPin = 10;
    cfg.loraFemPwrPin = 0; cfg.loraFemCsdPin = 0; cfg.loraFemRxPin = 0; cfg.loraFemTxPin = 0; cfg.loraVextPin = 21;
    cfg.sensorSdaPin = 17; cfg.sensorSclPin = 18; cfg.intOledSda = 17; cfg.intOledScl = 18; cfg.intOledRst = 21;
    cfg.batAdcPin = 1; cfg.batDivMult = 4.90f; cfg.ledLoraPin = 35;
    cfg.loraEnabled = true; cfg.loraTxEnabled = true; cfg.internalOledEnabled = true; cfg.extDispBus = 0; cfg.pca9685Enabled = false;
    cfg.enabledModulesMask = 15;
  } else if (p == "c3") {
    cfg.loraCsPin = 7; cfg.loraDio1Pin = 3; cfg.loraRstPin = 2; cfg.loraBusyPin = 10;
    cfg.loraSckPin = 4; cfg.loraMisoPin = 5; cfg.loraMosiPin = 6; cfg.loraFemRxPin = 20; cfg.loraVextPin = 0;
    cfg.sensorSdaPin = 8; cfg.sensorSclPin = 9; cfg.intOledSda = 8; cfg.intOledScl = 9; cfg.intOledRst = 0;
    cfg.batAdcPin = 0; cfg.solarAdcPin = 1; cfg.sdCsPin = 21; cfg.ledLoraPin = 8;
    cfg.loraEnabled = true; cfg.loraTxEnabled = true; cfg.internalOledEnabled = false; cfg.extDispBus = 0; cfg.enabledModulesMask = 7;
  } else if (p == "s3m") {
    cfg.loraCsPin = 10; cfg.loraDio1Pin = 4; cfg.loraRstPin = 5; cfg.loraBusyPin = 6;
    cfg.loraSckPin = 12; cfg.loraMisoPin = 13; cfg.loraMosiPin = 11; cfg.loraVextPin = 0;
    cfg.sensorSdaPin = 8; cfg.sensorSclPin = 9; cfg.intOledSda = 8; cfg.intOledScl = 9; cfg.batAdcPin = 1; cfg.ledLoraPin = 48;
    cfg.loraEnabled = true; cfg.loraTxEnabled = true; cfg.internalOledEnabled = false; cfg.extDispBus = 0; cfg.enabledModulesMask = 15;
  } else if (p == "cls" || p == "clse") {
    cfg.loraCsPin = 5; cfg.loraDio1Pin = 26; cfg.loraRstPin = 14; cfg.loraBusyPin = 27;
    cfg.loraSckPin = 18; cfg.loraMisoPin = 19; cfg.loraMosiPin = 23;
    cfg.loraFemRxPin = (p == "clse" ? 4 : 0); cfg.loraFemTxPin = (p == "clse" ? 16 : 0); cfg.loraVextPin = 0;
    cfg.sensorSdaPin = 21; cfg.sensorSclPin = 22; cfg.intOledSda = 21; cfg.intOledScl = 22; cfg.batAdcPin = 35; cfg.ledLoraPin = 2;
    cfg.loraEnabled = true; cfg.loraTxEnabled = true; cfg.internalOledEnabled = false; cfg.extDispBus = 0; cfg.enabledModulesMask = 15;
  } else {
    Serial.println("[USB] Неизвестный пресет. Доступны: zero, v43, v42, v3, c3, s3m, cls, clse");
    return;
  }
  cfg.cleanBootMode = false;
  strlcpy(cfg.hwPresetId, p.c_str(), sizeof(cfg.hwPresetId));
  saveConfig();
  Serial.println("[USB] Применён пресет [" + p + "]. Перезагрузка...");
  delay(300); ESP.restart();
}

void processStationCmd(String line) {
  line.trim();
  if (line.length() == 0) return;
  if (line.startsWith("wifi ")) {
    int sp = line.lastIndexOf(' ');
    if (sp > 5) {
      String ssid = line.substring(5, sp), pass = line.substring(sp + 1);
      ssid.trim(); pass.trim();
      Serial.println("[USB] Сохраняю Wi-Fi [" + ssid + "] и перезагружаюсь...");
      strlcpy(cfg.wifiSsid, ssid.c_str(), sizeof(cfg.wifiSsid));
      strlcpy(cfg.wifiPass, pass.c_str(), sizeof(cfg.wifiPass));
      saveWifiEntry(ssid, pass);
      cfg.cleanBootMode = false;
      cfg.radio24Mode = 0; saveConfig(); delay(300); ESP.restart();
    } else {
      Serial.println("[USB] Формат: wifi ИМЯ_СЕТИ ПАРОЛЬ");
    }
  } else if (line.startsWith("mode ")) {
    uint8_t m = line.substring(5).toInt();
    cfg.radio24Mode = (m <= 2) ? m : 0;
    saveConfig(); delay(200); ESP.restart();
  } else if (line == "scan") { triggerNodeScan(); }
  else if (line == "ble_pair") { state.bleAdvUntilMs = millis() + 60000UL; BLEDevice::startAdvertising(); addSysLog("BLE", "Окно спаривания открыто на 60 сек"); }
  else if (line == "next") { state.nextSlideRequested = true; }
  else if (line == "wake") { triggerJarvisWake(); }
  else if (line == "r1") { setRelayState(1, !state.relay1State); }
  else if (line == "r2") { setRelayState(2, !state.relay2State); }
  else if (line.startsWith("tmr ")) { uint32_t s = line.substring(4).toInt(); if (s > 0) startTimerSec(s); else stopTimer(); }
  else if (line.startsWith("chat ")) { String m = line.substring(5); m.trim(); if (m.length() > 0) { addChatMessage("ВЫ(BLE)", m, false); sendLoraTextMessage(m, "broadcast"); } }
  else if (line.startsWith("ai ")) { String m = line.substring(3); m.trim(); if (m.length() > 0) { addChatMessage("ВЫ(BLE)", m, false); askKoboldAi(m); } }
  else if (line.startsWith("dm ")) { int sp = line.indexOf(' ', 3); if (sp > 3) { String to = line.substring(3, sp), m = line.substring(sp + 1); m.trim(); if (m.length() > 0) { addChatMessage("ВЫ->" + to, m, false); sendLoraTextMessage(m, to); } } }
  else if (line == "get_cfg") {
    extern String buildFullConfigJson();
    extern void sendBleLine(const String &line);
    String full = buildFullConfigJson();
    int tot = (full.length() + 119) / 120;
    for (int p = 0; p < tot; p++) {
      String ch = full.substring(p * 120, min((int)full.length(), (p + 1) * 120));
      ch.replace("\\", "\\\\"); ch.replace("\"", "\\\"");
      sendBleLine("{\"tp\":\"cfg\",\"p\":" + String(p + 1) + ",\"n\":" + String(tot) + ",\"d\":\"" + ch + "\"}");
    }
  }
  else if (line.startsWith("cfg_set ")) {
    extern String bleCfgRxBuf;
    bleCfgRxBuf += line.substring(8);
  }
  else if (line.startsWith("cfg_save ")) {
    extern String bleCfgRxBuf;
    extern void applyJsonConfigString(const String &rawBody);
    bool reb = (line.substring(9).toInt() == 1);
    if (bleCfgRxBuf.length() > 2) { cfg.cleanBootMode = false; applyJsonConfigString(bleCfgRxBuf); bleCfgRxBuf = ""; }
    if (reb) { delay(250); ESP.restart(); }
  }
  else if (line.startsWith("br ")) { uint8_t b = constrain(line.substring(3).toInt(), 5, 255); cfg.internalOledBrightness = b; cfg.extDispBrightness = b; state.brightnessDirty = true; saveConfig(); }
  else if (line == "inv") { cfg.invertDisplay = !cfg.invertDisplay; saveConfig(); }
  else if (line == "car") { cfg.manualCarousel = !cfg.manualCarousel; saveConfig(); }
  else if (line == "alm") { cfg.alarmEnabled = !cfg.alarmEnabled; saveConfig(); }
  else if (line == "clrlog") { state.sysLogs.clear(); rtcSavedLogCnt = 0; prefs.begin("mesh_ai_hub", false); prefs.remove("l_logs"); prefs.end(); }
  else if (line == "clean_boot" || line == "reset_zero") { applySerialCleanBoot(); }
  else if (line == "presets" || line == "help") { Serial.println("[USB] Команды: clean_boot | preset <v43|v42|v3|c3|s3m|cls|clse|zero> | spool_stat | spool_pull | spool_push <JSON> | wifi <SSID> <PASS> | ip | scan | reboot"); }
  else if (line.startsWith("preset ")) { applySerialBoardPreset(line.substring(7)); }
  else if (line == "spool_stat") {
    refreshDtnPendingCounters();
    Serial.printf("[DTN] Очередь: MQ1=%lu | MQ2=%lu | MQ3=%lu | Лок.брокер клиенты=%u\n", (unsigned long)state.dtnPendingMq1, (unsigned long)state.dtnPendingMq2, (unsigned long)state.dtnPendingMq3, state.localBrokerClients);
  }
  else if (line == "spool_pull") {
    fs::FS* fs = getDtnFs(); String fp = getDtnDayDir(0) + "/lora.jsonl";
    if (fs && fs->exists(fp)) {
      File f = fs->open(fp, FILE_READ);
      while (f && f.available()) Serial.println("SPOOL_LINE:" + f.readStringUntil('\n'));
      if (f) f.close();
    }
    Serial.println("SPOOL_EOF");
  }
  else if (line.startsWith("spool_push ")) {
    String js = line.substring(11); js.trim();
    if (js.startsWith("{")) {
      fs::FS* fs = getDtnFs(); String dir = getDtnDayDir(0); ensureDirRecursive(fs, dir);
      File f = fs ? fs->open(dir + "/usb.jsonl", FILE_APPEND) : File();
      if (f) { f.println(js); f.close(); Serial.println("[DTN] Принято по USB Type-C"); }
    }
  }
  else if (line == "reboot") { delay(200); ESP.restart(); }
}
class NusSrvCb : public BLEServerCallbacks {
  void onConnect(BLEServer* s) override {
    if (millis() > state.bleAdvUntilMs && state.bleAdvUntilMs != 0) {
      s->disconnect(s->getConnId());
      addSysLog("BLE", "Отклонён вход вне окна спаривания");
      return;
    }
    state.bleClientConnected = true; state.blePeerName = "Доверенный пульт";
    state.bleAdvUntilMs = 0;
  }
  void onDisconnect(BLEServer* s) override { state.bleClientConnected = false; state.blePeerName = ""; state.blePeerMac = ""; }
};

class NusRxCb : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) { processStationCmd(String(c->getValue().c_str())); }
};
void setupBleScanner() {
  if (!state.hasHwBle) { state.ipAddress = "NO HW BLE"; return; }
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
    String st = "{\"tp\":\"st\",\"chip\":\"" + state.chipModel + "\",\"wfHw\":" + String(state.hasHwWifi ? 1 : 0) +
                ",\"blHw\":" + String(state.hasHwBle ? 1 : 0) + ",\"t\":\"" + formatTimeHMS(loc) + "\",\"sat\":" + String(state.gpsSats) +
                ",\"acc\":\"" + fmtDist(state.accuracyMeters) + "\",\"in\":\"" + fmtTemp(state.homeTemp) +
                "\",\"ine\":\"" + hExt + "\",\"out\":\"" + fmtTemp(state.netTemp) + "\",\"oute\":\"" + nExt +
                "\",\"r1\":" + String(state.relay1State ? 1 : 0) + ",\"r2\":" + String(state.relay2State ? 1 : 0) +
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
void radioLoRaTask(void* pvParameters) {
  for (;;) {
    updateLoraMesh();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void netWebTask(void* pvParameters) {
  for (;;) {
    if (cfg.radio24Mode == 1) {
      updateBleScanner();
    } else if (cfg.radio24Mode == 0 && WiFi.status() == WL_CONNECTED) {
      if (checkRealInternet()) {
        updateInternetWeather();
        updateKoboldAiName();
      }
    }
    updateNtpAndClock();
    vTaskDelay(pdMS_TO_TICKS(25));
  }
}

void sensorsStorageTask(void* pvParameters) {
  for (;;) {
    if (i2cMutex != nullptr) xSemaphoreTake(i2cMutex, portMAX_DELAY);
    updateSlowSensorsAndGps();
    if (i2cMutex != nullptr) xSemaphoreGive(i2cMutex);
    vTaskDelay(pdMS_TO_TICKS(40));
  }
}

void ipPollTask(void* pvParameters) {
  static bool bootIpProbeDone = false;
  for (;;) {
    if (cfg.radio24Mode == 0 && WiFi.status() == WL_CONNECTED && cfg.ipAutoPollEnabled && millis() > 12000UL) {
      unsigned long intervalMs = (unsigned long)constrain((int)cfg.ipAutoPollMin, 1, 99) * 60000UL;
      std::vector<String> ipList;
      for (const auto &n : state.loraNodes) {
        if (n.via == "IP" && (!bootIpProbeDone || n.lastIpPollMs == 0 || (millis() - n.lastIpPollMs >= intervalMs))) {
          ipList.push_back(n.id);
        }
      }
      bool allOk = true;
      for (const auto &targetIp : ipList) {
        String res = runSingleIpSensorPoll(targetIp, cfg.ipAutoPollMin, !bootIpProbeDone, true);
        bool ok = (res.indexOf("\"ok\":1") >= 0);
        if (!ok) allOk = false;
        unsigned long endMs = millis();
        for (auto &nd : state.loraNodes) {
          if (nd.id == targetIp) {
            nd.lastIpPollMs = ok ? endMs : (endMs > intervalMs - 15000UL ? endMs - (intervalMs - 15000UL) : 1UL);
            break;
          }
        }
        vTaskDelay(pdMS_TO_TICKS(500));
      }
      if (allOk) bootIpProbeDone = true;
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void setup() {
  Serial.begin(115200); delay(500);
  esp_reset_reason_t rr = esp_reset_reason();
  const char* rrStr = (rr == ESP_RST_POWERON) ? "POWERON (Питание)" :
                      (rr == ESP_RST_EXT) ? "EXT_PIN (Кнопка RST)" :
                      (rr == ESP_RST_SW) ? "SW_RESET (Программный)" :
                      (rr == ESP_RST_PANIC) ? "PANIC (Сбой исключения)" :
                      (rr == ESP_RST_INT_WDT) ? "INT_WDT (Зависание прерываний)" :
                      (rr == ESP_RST_TASK_WDT) ? "TASK_WDT (Зависание задачи)" :
                      (rr == ESP_RST_WDT) ? "WDT (Сторожевой таймер)" :
                      (rr == ESP_RST_DEEPSLEEP) ? "DEEPSLEEP (Сон)" :
                      (rr == ESP_RST_BROWNOUT) ? "BROWNOUT (Просадка питания)" :
                      ((int)rr == 11) ? "USB_UART (Открыт Монитор порта)" : "OTHER";
  Serial.printf("\n[BOOT] 1. Start setup | Причина ребута: %s (%d)\n", rrStr, (int)rr);
  i2cMutex = xSemaphoreCreateBinary();
  if (i2cMutex != nullptr) xSemaphoreGive(i2cMutex);
  state.lastRebootReason = String(rrStr);
  loadConfig();
  initStorageModules();
  {
    fs::FS* fsBoot = getFlashFs();
    if (fsBoot && fsBoot->exists("/config/06_assistant_net.json")) {
      File cfBoot = fsBoot->open("/config/06_assistant_net.json", FILE_READ);
      if (cfBoot && cfBoot.size() > 20) {
        String rawCfg = cfBoot.readString();
        cfBoot.close();
        extern void applyJsonConfigString(const String &rawBody);
        applyJsonConfigString(rawCfg);
      } else if (cfBoot) cfBoot.close();
    }
  }
  if (rr == ESP_RST_PANIC || rr == ESP_RST_INT_WDT || rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT || rr == ESP_RST_BROWNOUT) {
    logErrorFile("REBOOT", "Аварийный перезапуск: " + String(rrStr));
  }
  addSysLog("BOOT", "Старт системы | Причина: " + String(rrStr));
  Serial.println("[BOOT] 2. Config & Storage loaded");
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
  Serial.println("[BOOT] 3. Radio24 start");
  if (cfg.radio24Mode == 1) setupBleScanner();
  else if (cfg.radio24Mode == 2) { WiFi.mode(WIFI_OFF); btStop(); state.ipAddress = "2.4G OFF"; addSysLog("2.4G", "Тихий режим: Wi-Fi и BLE выключены"); }
  else setupWifi();
  Serial.println("[BOOT] 4. Sensors & GPS");
  initSensorsAndGps();
  if (cfg.radio24Mode == 0) {
    initNtpService();
    if (WiFi.status() == WL_CONNECTED) syncInternetNtp();
  }
  Serial.println("[BOOT] 5. LoRa init");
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
  Serial.println("[BOOT] 6. Displays init");
  initDisplays();
  Serial.println("[BOOT] 7. WebServer init");
  if (cfg.radio24Mode == 0) initWebServer();
  Serial.println("[BOOT] 8. Ready!");
#if CONFIG_FREERTOS_UNICORE
  xTaskCreate(radioLoRaTask,      "radioLoRa", 8192, NULL, 3, NULL);
  xTaskCreate(netWebTask,         "netWeb",    8192, NULL, 2, NULL);
  xTaskCreate(sensorsStorageTask, "sensStore", 6144, NULL, 1, NULL);
  xTaskCreate(ipPollTask,         "ipPoll",    8192, NULL, 1, NULL);
#else
  xTaskCreatePinnedToCore(radioLoRaTask,      "radioLoRa", 8192, NULL, 3, NULL, 1);
  xTaskCreatePinnedToCore(netWebTask,         "netWeb",    8192, NULL, 2, NULL, 0);
  xTaskCreatePinnedToCore(sensorsStorageTask, "sensStore", 6144, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(ipPollTask,         "ipPoll",    8192, NULL, 1, NULL, 0);
#endif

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
  updateUiInputsFast();
  handleUsbSerialCommands();
  if (cfg.radio24Mode == 0) handleWebServer();
  updateDisplays();
  vTaskDelay(pdMS_TO_TICKS(5));
}


