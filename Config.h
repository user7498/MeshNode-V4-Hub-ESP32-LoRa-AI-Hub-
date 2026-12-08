#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <Preferences.h>
#include <vector>

#define SZ_16  16
#define SZ_32  32
#define SZ_64  64
#define SZ_128 128
#define SZ_256 256

   #define DEFAULT_WIFI_SSID "Имя_вашего_WiFi"
   #define DEFAULT_WIFI_PASS "Пароль_от_WiFi"

struct LoraNodeData {
  String id;
  String shortName;
  String via;
  float temp;
  float hum;
  float press;
  int rssi;
  float snr;
  unsigned long lastSeen;
  bool selectedForScreen;
};

struct ChatMessage {
  String sender;
  String text;
  String timeStr;
  bool isIncomingLora;
};

struct SystemConfig {
  char wifiSsid[SZ_32];
  char wifiPass[SZ_64];
  char apSsid[SZ_32];
  char apPass[SZ_32];
  char ntpPool[SZ_64];
  int gmtOffsetSec;
  bool ntpServerEnabled;
  bool imperialUnits;

  uint8_t mascotEmotion;
  char mascotPhrase[SZ_128];
  uint8_t buzzerPin;
  bool alarmEnabled;
  uint8_t alarmHour;
  uint8_t alarmMin;
  char alarmText[SZ_128];

  bool aiGatewayEnabled;
  char pcHostIp[SZ_32];
  uint16_t koboldPort;
  uint16_t bridgePort;
  bool forwardLoraToVoice;
  uint8_t relay1Pin;
  char relay1Name[SZ_32];
  uint8_t relay2Pin;
  char relay2Name[SZ_32];

  bool gpsEnabled;
  uint8_t gpsPwrPin;
  uint8_t gpsRxPin;
  uint8_t gpsTxPin;
  uint32_t gpsBaud;
  uint8_t coordSource;
  double fixedLat;
  double fixedLon;
  float fixedAlt;

  uint8_t sensorBaroModel;
  uint8_t sensorHumModel;
  float tempOffset;
  uint8_t sensorSdaPin;
  uint8_t sensorSclPin;
  bool loraEnabled;
  float loraFreq;
  uint8_t loraModemPreset;
  uint8_t loraRole;
  char nodeShortName[SZ_16];
  uint8_t loraCsPin;
  uint8_t loraDio1Pin;
  uint8_t loraRstPin;
  uint8_t loraBusyPin;
  uint8_t loraSckPin;
  uint8_t loraMisoPin;
  uint8_t loraMosiPin;

  bool mqttEnabled;
  char mqttServer[SZ_64];
  uint16_t mqttPort;
  char mqttUser[SZ_32];
  char mqttPass[SZ_64];
  char mqttTopic[SZ_128];
  bool mqttBridgeLora;

  bool internalOledEnabled;
  bool internalOledMirror;
  uint8_t internalOledBrightness;
  uint8_t intOledSda;
  uint8_t intOledScl;
  uint8_t intOledRst;

  uint8_t extDispBus;
  uint8_t extDispChip;
  uint16_t extDispW;
  uint16_t extDispH;
  uint8_t extDispBrightness;
  uint8_t extDispSdaMosi;
  uint8_t extDispSclSclk;
  uint8_t extDispCs;
  uint8_t extDispDc;
  uint8_t extDispRst;
  uint8_t extDispBl;

  uint8_t btnPin;
  uint16_t carouselSec;
  bool faceScreenEnabled;
  bool clockScreenEnabled;
  bool ntpScreenEnabled;
  bool chatScreenEnabled;
  char savedLoraIds[SZ_256];
};

struct SystemState {
  bool gpsHasFix = false;
  uint32_t gpsSats = 0;
  float gpsHdop = 99.9;
  float accuracyMeters = 999.0;
  double curLat = 55.1711;
  double curLon = 59.6508;
  float curAlt = 400.0;
  time_t gpsEpoch = 0;
  time_t netEpoch = 0;
  bool netTimeSynced = false;
  unsigned long lastGpsSyncMs = 0;
  unsigned long lastNetSyncMs = 0;

  bool alarmRinging = false;
  int lastAlarmTriggerMin = -1;
  bool timerRunning = false;
  uint32_t timerRemainingSec = 0;
  bool timerRinging = false;

  float homeTemp = NAN;
  float homeHum = NAN;
  float homePress = NAN;
  float netTemp = NAN;
  float netHum = NAN;
  float netPress = NAN;
  int netWeatherCode = -1;
  bool weatherOk = false;

  bool relay1State = false;
  bool relay2State = false;
  bool pcOnline = false;
  bool voiceListening = false;
  unsigned long voiceActiveUntil = 0;
  String ntpEyeStr = "^ ^";
  String facePhraseRuntime = "";

  bool brightnessDirty = false;
  bool nextSlideRequested = false;

  String ipAddress = "0.0.0.0";
  bool mqttConnected = false;
  unsigned long loraScanUntil = 0;
  uint32_t loraRxCount = 0;
  uint32_t loraTxCount = 0;
  std::vector<LoraNodeData> loraNodes;
  std::vector<ChatMessage> chatHistory;
  bool newChatAlert = false;
};

extern SystemConfig cfg;
extern SystemState state;
extern Preferences prefs;

inline float convTemp(float c) { return isnan(c) ? NAN : (cfg.imperialUnits ? (c * 1.8f + 32.0f) : c); }
inline const char* unitTemp() { return cfg.imperialUnits ? "\xC2\xB0""F" : "\xC2\xB0""C"; }
inline float convPress(float mm) { return isnan(mm) ? NAN : (cfg.imperialUnits ? (mm * 0.0393701f) : mm); }
inline const char* unitPress() { return cfg.imperialUnits ? "inHg" : "mmHg"; }
inline float convDist(float m) { return isnan(m) ? NAN : (cfg.imperialUnits ? (m * 3.28084f) : m); }
inline const char* unitDist() { return cfg.imperialUnits ? "ft" : "m"; }

inline String fmtTemp(float c) {
  if (isnan(c)) return "--.-";
  char b[SZ_16]; snprintf(b, sizeof(b), "%.1f%s", convTemp(c), unitTemp()); return String(b);
}
inline String fmtPress(float mm) {
  if (isnan(mm)) return "---";
  char b[SZ_16];
  if (cfg.imperialUnits) snprintf(b, sizeof(b), "%.2f inHg", convPress(mm));
  else snprintf(b, sizeof(b), "%.0f mm", mm);
  return String(b);
}
inline String fmtDist(float m) {
  if (isnan(m)) return "--";
  char b[SZ_16]; snprintf(b, sizeof(b), "%.1f%s", convDist(m), unitDist()); return String(b);
}
void loadConfig() {
  prefs.begin("mesh_ai_hub", true);
  strlcpy(cfg.wifiSsid, prefs.getString("w_ssid", DEFAULT_WIFI_SSID).c_str(), sizeof(cfg.wifiSsid));
  strlcpy(cfg.wifiPass, prefs.getString("w_pass", DEFAULT_WIFI_PASS).c_str(), sizeof(cfg.wifiPass));
  strlcpy(cfg.apSsid, prefs.getString("ap_ssid", "MeshNode-V4").c_str(), sizeof(cfg.apSsid));
  strlcpy(cfg.apPass, prefs.getString("ap_pass", "12345678").c_str(), sizeof(cfg.apPass));
  strlcpy(cfg.ntpPool, prefs.getString("ntp_pool", "ru.pool.ntp.org").c_str(), sizeof(cfg.ntpPool));
  cfg.gmtOffsetSec = prefs.getInt("gmt_off", 18000);
  cfg.ntpServerEnabled = prefs.getBool("ntp_srv", true);
  cfg.imperialUnits = prefs.getBool("imp_u", false);

  cfg.mascotEmotion = prefs.getUChar("m_emo", 0);
  strlcpy(cfg.mascotPhrase, prefs.getString("m_phr", "Система в норме").c_str(), sizeof(cfg.mascotPhrase));
  cfg.buzzerPin = prefs.getUChar("buz_pin", 0);
  cfg.alarmEnabled = prefs.getBool("al_en", false);
  cfg.alarmHour = prefs.getUChar("al_h", 7);
  cfg.alarmMin = prefs.getUChar("al_m", 30);
  strlcpy(cfg.alarmText, prefs.getString("al_txt", "Доброе утро!").c_str(), sizeof(cfg.alarmText));

  cfg.aiGatewayEnabled = prefs.getBool("ai_en", true);
  strlcpy(cfg.pcHostIp, prefs.getString("pc_ip", "192.168.1.100").c_str(), sizeof(cfg.pcHostIp));
  cfg.koboldPort = prefs.getUShort("kb_port", 5001);
  cfg.bridgePort = prefs.getUShort("br_port", 5050);
  cfg.forwardLoraToVoice = prefs.getBool("fw_voice", true);
  cfg.relay1Pin = prefs.getUChar("r1_pin", 0);
  strlcpy(cfg.relay1Name, prefs.getString("r1_name", "Свет").c_str(), sizeof(cfg.relay1Name));
  cfg.relay2Pin = prefs.getUChar("r2_pin", 0);
  strlcpy(cfg.relay2Name, prefs.getString("r2_name", "Реле 2").c_str(), sizeof(cfg.relay2Name));

  cfg.gpsEnabled = prefs.getBool("gps_en", true);
  cfg.gpsPwrPin = prefs.getUChar("gps_pwr", 34);
  cfg.gpsRxPin = prefs.getUChar("gps_rx", 42);
  cfg.gpsTxPin = prefs.getUChar("gps_tx", 41);
  cfg.gpsBaud = prefs.getUInt("gps_baud", 9600);
  cfg.coordSource = prefs.getUChar("c_src", 0);
  cfg.fixedLat = prefs.getDouble("f_lat", 55.1711);
  cfg.fixedLon = prefs.getDouble("f_lon", 59.6508);
  cfg.fixedAlt = prefs.getFloat("f_alt", 400.0);

  cfg.sensorBaroModel = prefs.getUChar("s_baro", 1);
  cfg.sensorHumModel = prefs.getUChar("s_hum", 1);
  cfg.tempOffset = prefs.getFloat("t_off", 0.0f);
  cfg.sensorSdaPin = prefs.getUChar("s_sda", 17);
  cfg.sensorSclPin = prefs.getUChar("s_scl", 18);

  cfg.loraEnabled = prefs.getBool("lora_en", true);
  cfg.loraFreq = prefs.getFloat("lora_frq", 868.075);
  cfg.loraModemPreset = prefs.getUChar("l_pre", 0);
  cfg.loraRole = prefs.getUChar("l_role", 0);
  strlcpy(cfg.nodeShortName, prefs.getString("n_name", "684c").c_str(), sizeof(cfg.nodeShortName));
  cfg.loraCsPin = prefs.getUChar("l_cs", 8);
  cfg.loraDio1Pin = prefs.getUChar("l_dio1", 14);
  cfg.loraRstPin = prefs.getUChar("l_rst", 12);
  cfg.loraBusyPin = prefs.getUChar("l_busy", 13);
  cfg.loraSckPin = prefs.getUChar("l_sck", 9);
  cfg.loraMisoPin = prefs.getUChar("l_miso", 11);
  cfg.loraMosiPin = prefs.getUChar("l_mosi", 10);

  cfg.mqttEnabled = prefs.getBool("mq_en", true);
  strlcpy(cfg.mqttServer, prefs.getString("mq_srv", "mqtt.onemesh.ru").c_str(), sizeof(cfg.mqttServer));
  cfg.mqttPort = prefs.getUShort("mq_prt", 1883);
  strlcpy(cfg.mqttUser, prefs.getString("mq_usr", "onemeshd").c_str(), sizeof(cfg.mqttUser));
  strlcpy(cfg.mqttPass, prefs.getString("mq_pwd", "onecat").c_str(), sizeof(cfg.mqttPass));
  strlcpy(cfg.mqttTopic, prefs.getString("mq_top", "ru/mesh/zla/#").c_str(), sizeof(cfg.mqttTopic));
  cfg.mqttBridgeLora = prefs.getBool("mq_br", true);

  cfg.internalOledEnabled = prefs.getBool("io_en", true);
  cfg.internalOledMirror = prefs.getBool("io_mir", false);
  cfg.internalOledBrightness = prefs.getUChar("io_br", 200);
  cfg.intOledSda = prefs.getUChar("io_sda", 17);
  cfg.intOledScl = prefs.getUChar("io_scl", 18);
  cfg.intOledRst = prefs.getUChar("io_rst", 21);

  cfg.extDispBus = prefs.getUChar("ed_bus", 2);
  cfg.extDispChip = prefs.getUChar("ed_chip", 2);
  cfg.extDispW = prefs.getUShort("ed_w", 240);
  cfg.extDispH = prefs.getUShort("ed_h", 240);
  cfg.extDispBrightness = prefs.getUChar("ed_br", 220);
  cfg.extDispSdaMosi = prefs.getUChar("ed_mosi", 45);
  cfg.extDispSclSclk = prefs.getUChar("ed_sclk", 47);
  cfg.extDispCs = prefs.getUChar("ed_cs", 48);
  cfg.extDispDc = prefs.getUChar("ed_dc", 15);
  cfg.extDispRst = prefs.getUChar("ed_rst", 16);
  cfg.extDispBl = prefs.getUChar("ed_bl", 6);

  cfg.btnPin = prefs.getUChar("btn_pin", 0);
  cfg.carouselSec = prefs.getUShort("car_sec", 0);
  cfg.faceScreenEnabled = prefs.getBool("sc_face", true);
  cfg.clockScreenEnabled = prefs.getBool("sc_clk", true);
  cfg.ntpScreenEnabled = prefs.getBool("sc_ntp", true);
  cfg.chatScreenEnabled = prefs.getBool("sc_chat", true);
  strlcpy(cfg.savedLoraIds, prefs.getString("l_ids", "").c_str(), sizeof(cfg.savedLoraIds));
  prefs.end();
}

void saveConfig() {
  prefs.begin("mesh_ai_hub", false);
  prefs.putString("w_ssid", cfg.wifiSsid);
  prefs.putString("w_pass", cfg.wifiPass);
  prefs.putString("ap_ssid", cfg.apSsid);
  prefs.putString("ap_pass", cfg.apPass);
  prefs.putString("ntp_pool", cfg.ntpPool);
  prefs.putInt("gmt_off", cfg.gmtOffsetSec);
  prefs.putBool("ntp_srv", cfg.ntpServerEnabled);
  prefs.putBool("imp_u", cfg.imperialUnits);

  prefs.putUChar("m_emo", cfg.mascotEmotion);
  prefs.putString("m_phr", cfg.mascotPhrase);
  prefs.putUChar("buz_pin", cfg.buzzerPin);
  prefs.putBool("al_en", cfg.alarmEnabled);
  prefs.putUChar("al_h", cfg.alarmHour);
  prefs.putUChar("al_m", cfg.alarmMin);
  prefs.putString("al_txt", cfg.alarmText);

  prefs.putBool("ai_en", cfg.aiGatewayEnabled);
  prefs.putString("pc_ip", cfg.pcHostIp);
  prefs.putUShort("kb_port", cfg.koboldPort);
  prefs.putUShort("br_port", cfg.bridgePort);
  prefs.putBool("fw_voice", cfg.forwardLoraToVoice);
  prefs.putUChar("r1_pin", cfg.relay1Pin);
  prefs.putString("r1_name", cfg.relay1Name);
  prefs.putUChar("r2_pin", cfg.relay2Pin);
  prefs.putString("r2_name", cfg.relay2Name);

  prefs.putBool("gps_en", cfg.gpsEnabled);
  prefs.putUChar("gps_pwr", cfg.gpsPwrPin);
  prefs.putUChar("gps_rx", cfg.gpsRxPin);
  prefs.putUChar("gps_tx", cfg.gpsTxPin);
  prefs.putUInt("gps_baud", cfg.gpsBaud);
  prefs.putUChar("c_src", cfg.coordSource);
  prefs.putDouble("f_lat", cfg.fixedLat);
  prefs.putDouble("f_lon", cfg.fixedLon);
  prefs.putFloat("f_alt", cfg.fixedAlt);

  prefs.putUChar("s_baro", cfg.sensorBaroModel);
  prefs.putUChar("s_hum", cfg.sensorHumModel);
  prefs.putFloat("t_off", cfg.tempOffset);
  prefs.putUChar("s_sda", cfg.sensorSdaPin);
  prefs.putUChar("s_scl", cfg.sensorSclPin);

  prefs.putBool("lora_en", cfg.loraEnabled);
  prefs.putFloat("lora_frq", cfg.loraFreq);
  prefs.putUChar("l_pre", cfg.loraModemPreset);
  prefs.putUChar("l_role", cfg.loraRole);
  prefs.putString("n_name", cfg.nodeShortName);
  prefs.putUChar("l_cs", cfg.loraCsPin);
  prefs.putUChar("l_dio1", cfg.loraDio1Pin);
  prefs.putUChar("l_rst", cfg.loraRstPin);
  prefs.putUChar("l_busy", cfg.loraBusyPin);
  prefs.putUChar("l_sck", cfg.loraSckPin);
  prefs.putUChar("l_miso", cfg.loraMisoPin);
  prefs.putUChar("l_mosi", cfg.loraMosiPin);

  prefs.putBool("mq_en", cfg.mqttEnabled);
  prefs.putString("mq_srv", cfg.mqttServer);
  prefs.putUShort("mq_prt", cfg.mqttPort);
  prefs.putString("mq_usr", cfg.mqttUser);
  prefs.putString("mq_pwd", cfg.mqttPass);
  prefs.putString("mq_top", cfg.mqttTopic);
  prefs.putBool("mq_br", cfg.mqttBridgeLora);

  prefs.putBool("io_en", cfg.internalOledEnabled);
  prefs.putBool("io_mir", cfg.internalOledMirror);
  prefs.putUChar("io_br", cfg.internalOledBrightness);
  prefs.putUChar("io_sda", cfg.intOledSda);
  prefs.putUChar("io_scl", cfg.intOledScl);
  prefs.putUChar("io_rst", cfg.intOledRst);

  prefs.putUChar("ed_bus", cfg.extDispBus);
  prefs.putUChar("ed_chip", cfg.extDispChip);
  prefs.putUShort("ed_w", cfg.extDispW);
  prefs.putUShort("ed_h", cfg.extDispH);
  prefs.putUChar("ed_br", cfg.extDispBrightness);
  prefs.putUChar("ed_mosi", cfg.extDispSdaMosi);
  prefs.putUChar("ed_sclk", cfg.extDispSclSclk);
  prefs.putUChar("ed_cs", cfg.extDispCs);
  prefs.putUChar("ed_dc", cfg.extDispDc);
  prefs.putUChar("ed_rst", cfg.extDispRst);
  prefs.putUChar("ed_bl", cfg.extDispBl);

  prefs.putUChar("btn_pin", cfg.btnPin);
  prefs.putUShort("car_sec", cfg.carouselSec);
  prefs.putBool("sc_face", cfg.faceScreenEnabled);
  prefs.putBool("sc_clk", cfg.clockScreenEnabled);
  prefs.putBool("sc_ntp", cfg.ntpScreenEnabled);
  prefs.putBool("sc_chat", cfg.chatScreenEnabled);
  prefs.putString("l_ids", cfg.savedLoraIds);
  prefs.end();
}

#endif
