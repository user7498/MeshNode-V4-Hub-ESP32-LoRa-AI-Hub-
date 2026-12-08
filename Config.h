#ifndef CONFIG_H
#define CONFIG_H
#include <Arduino.h>
#include <Preferences.h>
#include <sys/time.h>
#include <vector>

RTC_NOINIT_ATTR uint32_t rtcNoInitMagic;
RTC_NOINIT_ATTR time_t   rtcNoInitUtc;

inline void preserveClockNow(bool writeFlash) {
  time_t nowUtc = time(nullptr);
  if (nowUtc < 1700000000L) return;
  rtcNoInitUtc = nowUtc;
  rtcNoInitMagic = 0x5A3C96A5UL;
  if (writeFlash) {
    extern Preferences prefs;
    prefs.begin("mesh_ai_hub", false);
    prefs.putULong("last_utc", (uint32_t)nowUtc);
    prefs.end();
  }
}

inline void restoreClockOnBoot() {
  time_t targetUtc = 0;
  if (rtcNoInitMagic == 0x5A3C96A5UL && rtcNoInitUtc > 1700000000L) {
    targetUtc = rtcNoInitUtc + 2;
  } else {
    extern Preferences prefs;
    prefs.begin("mesh_ai_hub", true);
    uint32_t saved = prefs.getULong("last_utc", 0);
    prefs.end();
    if (saved > 1700000000UL) targetUtc = (time_t)saved;
  }
  if (targetUtc > 0) {
    struct timeval tv = { .tv_sec = targetUtc, .tv_usec = 0 };
    settimeofday(&tv, nullptr);
  }
}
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
  String longName;
  String via;
  float temp;
  float hum;
  float press;
  float wind;
  float light;
  float liquid;
  int rssi;
  float snr;
  unsigned long lastSeen;
  bool selectedForScreen;
  uint8_t pubKey[SZ_32];
  bool hasPubKey = false;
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
  uint8_t radio24Mode;
  uint8_t wifiTxPower;
  bool wifiLongRange;
  bool manualCarousel;
  bool invertDisplay;
  uint8_t launcherBtnPin;
  bool launcherScreenEnabled;
  uint8_t touchType;
  uint8_t touchPin1;
  uint8_t touchPin2;
  uint8_t touchPin3;
  uint8_t touchPin4;
  uint8_t touchRot;
  uint8_t mascotEmotion;
  char mascotPhrase[SZ_128];
  uint8_t buzzerPin;
  bool alarmEnabled;
  uint8_t alarmHour;
  uint8_t alarmMin;
  uint8_t alarmDaysMask;
  char alarmText[SZ_128];
  bool aiGatewayEnabled;
  char pcHostIp[SZ_32];
  char aiName[SZ_32];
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
  uint8_t sensorLightModel;
  uint8_t sensorLightPin;
  uint8_t sensorWindModel;
  uint8_t sensorWindPin;
  uint8_t sensorLiqModel;
  uint8_t sensorLiqPin1;
  uint8_t sensorLiqPin2;
  uint16_t tankEmptyCm;
  uint8_t sensorDs18Pin;
  float tempOffset;
  uint8_t sensorSdaPin;
  uint8_t sensorSclPin;
  bool loraEnabled;
  bool loraTxEnabled;
  bool loraUseLdo;
  float loraFreq;
  float loraFreqOffset;
  uint8_t loraChanNum;
  bool loraCustomModem;
  uint8_t loraModemPreset;
  float loraBw;
  uint8_t loraSf;
  uint8_t loraCr;
  uint8_t loraRole;
  uint8_t loraRebroadcast;
  uint8_t loraHopLimit;
  uint16_t loraBeaconSec;
  uint16_t loraPosSec;
  bool loraUnlicensed;
  bool loraOkToMqtt;
  bool loraChanUplink;
  bool loraChanDownlink;
  int8_t loraTxPower;
  uint8_t loraTcxo;
  uint8_t loraRxBoost;
  uint8_t loraLdro;
  char nodeShortName[SZ_16];
  char nodeLongName[SZ_32];
  char loraChanName[SZ_32];
  char loraChanPsk[SZ_64];
  char loraPrivKey[SZ_64];
  char loraPubKey[SZ_64];
  bool loraAllowLegacyDm;
  uint8_t loraCsPin;
  uint8_t loraDio1Pin;
  uint8_t loraRstPin;
  uint8_t loraBusyPin;
  uint8_t loraSckPin;
  uint8_t loraMisoPin;
  uint8_t loraMosiPin;
  uint8_t loraFemPwrPin;
  uint8_t loraFemCsdPin;
  uint8_t loraFemRxPin;
  uint8_t loraFemTxPin;
  uint8_t loraVextPin;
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
  bool statusScreenEnabled;
  bool clockScreenEnabled;
  bool ntpScreenEnabled;
  bool chatScreenEnabled;
  bool calScreenEnabled;
  uint8_t ledLoraPin;
  uint8_t ledTimerPin;
  uint8_t ledTempPin;
  uint8_t ledAlarmPin;
  uint8_t ledNet24Pin;
  uint8_t ledGpsPin;
  uint8_t ledMqttPin;
  uint8_t rgbMode;
  uint8_t rgbRPin;
  uint8_t rgbGPin;
  uint8_t rgbBPin;
  uint8_t usbDetectPin;
  uint8_t solarAdcPin;
  float solarMaxV;
  uint8_t batAdcPin;
  float batDivMult;
  uint8_t ledNormPct;
  uint8_t ledErrPct;
  uint8_t nightDimPct;
  char savedLoraIds[SZ_256];
};
struct SystemState {
  unsigned long ledLoraFlashUntil = 0;
  unsigned long ledTempFlashUntil = 0;
  bool weatherSlideActive = false;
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
  unsigned long timerEndMs = 0;
  bool timerRinging = false;
  float homeTemp = NAN;
  float homeHum = NAN;
  float homePress = NAN;
  float homeLight = NAN;
  float homeWind = NAN;
  float homeLiquid = NAN;
  float netTemp = NAN;
  float netHum = NAN;
  float netPress = NAN;
  int netWeatherCode = -1;
  bool weatherOk = false;
  float netWindSpeed = NAN;
  int netWindDir = -1;
  bool relay1State = false;
  bool relay2State = false;
  bool pcOnline = false;
  bool voiceListening = false;
  unsigned long voiceActiveUntil = 0;
  String ntpEyeStr = "^ ^";
  String facePhraseRuntime = "";
  bool brightnessDirty = false;
  bool nextSlideRequested = false;
  bool rebootRequested = false;
  unsigned long rebootAtMs = 0;
  String loraDebug = "Init...";
  std::vector<String> loraRxLog;
  std::vector<String> loraTxLog;
  std::vector<String> sysLogs;
  String ipAddress = "0.0.0.0";
  bool mqttConnected = false;
  unsigned long loraScanUntil = 0;
  uint32_t loraRxCount = 0;
  uint32_t loraTxCount = 0;
  std::vector<LoraNodeData> loraNodes;
  std::vector<ChatMessage> chatHistory;
  bool newChatAlert = false;
  int pressTrend = 0;
  bool unreadMeshMsg = false;
  uint32_t ntpCountdownSec = 0;
  String runtimeAiName = "";
  bool usbPresent = false;
  float batVolts = 0.0f;
  int batPct = -1;
  bool batCharging = false;
  float solarVolts = 0.0f;
  int solarPct = -1;
  bool chatSlideActive = false;
  int diagLedTarget = -1;
  bool diagLedIsErr = false;
  bool menuOpen = false;
  uint8_t menuLevel = 0;
  uint8_t menuSub = 0;
  uint8_t menuIdx = 0;
  unsigned long menuLastActMs = 0;
  uint8_t osdType = 0;
  unsigned long osdUntil = 0;
  String osdText = "";
  bool wpsActive = false;
  unsigned long wpsUntilMs = 0;
  String wpsStatus = "Ожидание";
  String wpsFoundSsid = "";
  String wpsFoundPass = "";
  bool launcherActive = false;
  uint8_t launcherIdx = 0;
  unsigned long launcherLastActMs = 0;
};
extern SystemConfig cfg;
extern SystemState state;
extern Preferences prefs;
RTC_DATA_ATTR char rtcSavedLogs[14][180];
RTC_DATA_ATTR uint8_t rtcSavedLogCnt = 0;

inline void saveLoraLogsToNvs() {
  String dump = "";
  for (uint8_t i = 0; i < rtcSavedLogCnt && i < 14; i++) dump += String(rtcSavedLogs[i]) + "\n";
  prefs.begin("mesh_ai_hub", false);
  prefs.putString("l_logs", dump);
  prefs.end();
}

inline void addSysLog(const String &tag, const String &msg) {
  extern time_t getActiveLocalTime();
  time_t loc = getActiveLocalTime();
  char tBuf[SZ_32];
  if (loc > 0) {
    struct tm ti; gmtime_r(&loc, &ti);
    snprintf(tBuf, sizeof(tBuf), "%02d.%02d %02d:%02d:%02d | %.1fs", ti.tm_mday, ti.tm_mon + 1, ti.tm_hour, ti.tm_min, ti.tm_sec, millis() / 1000.0f);
  } else {
    snprintf(tBuf, sizeof(tBuf), "--.-- --:--:-- | %.1fs", millis() / 1000.0f);
  }
  String line = "[" + String(tBuf) + "] [" + tag + "] " + msg;
  Serial.println(line);
  state.sysLogs.push_back(line);
  if (state.sysLogs.size() > 60) state.sysLogs.erase(state.sysLogs.begin());
  if (tag.startsWith("LORA")) {
    if (rtcSavedLogCnt >= 14) { memmove(rtcSavedLogs[0], rtcSavedLogs[1], 13 * 180); rtcSavedLogCnt = 13; }
    strlcpy(rtcSavedLogs[rtcSavedLogCnt++], line.c_str(), 180);
    if (cfg.radio24Mode == 2) saveLoraLogsToNvs();
  }
}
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
String getSavedWifiRaw() {
  prefs.begin("mesh_ai_hub", true);
  String s = prefs.getString("wf_list", "");
  prefs.end();
  return s;
}

void saveWifiEntry(const String &ssid, const String &pass) {
  if (ssid.length() == 0) return;
  String cur = getSavedWifiRaw(), out = ssid + "\t" + pass + "\n";
  int p = 0, cnt = 1;
  while (p < (int)cur.length() && cnt < 6) {
    int nl = cur.indexOf('\n', p);
    String ln = (nl >= 0) ? cur.substring(p, nl) : cur.substring(p);
    int tab = ln.indexOf('\t');
    if (tab > 0 && ln.substring(0, tab) != ssid) { out += ln + "\n"; cnt++; }
    if (nl < 0) break; else p = nl + 1;
  }
  prefs.begin("mesh_ai_hub", false);
  prefs.putString("wf_list", out);
  prefs.end();
}

void deleteWifiEntry(const String &ssid) {
  String cur = getSavedWifiRaw(), out = "";
  int p = 0;
  while (p < (int)cur.length()) {
    int nl = cur.indexOf('\n', p);
    String ln = (nl >= 0) ? cur.substring(p, nl) : cur.substring(p);
    int tab = ln.indexOf('\t');
    if (tab > 0 && ln.substring(0, tab) != ssid) out += ln + "\n";
    if (nl < 0) break; else p = nl + 1;
  }
  prefs.begin("mesh_ai_hub", false);
  prefs.putString("wf_list", out);
  prefs.end();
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
  cfg.radio24Mode = prefs.getUChar("r24_mode", 0);
  cfg.wifiTxPower = prefs.getUChar("wf_pwr", 2);
  cfg.wifiLongRange = prefs.getBool("wf_lr", false);
  cfg.manualCarousel = prefs.getBool("man_car", false);
  cfg.invertDisplay = prefs.getBool("inv_dsp", false);
  cfg.launcherBtnPin = prefs.getUChar("lnc_btn", 0);
  cfg.launcherScreenEnabled = prefs.getBool("lnc_scr", true);
  cfg.touchType = prefs.getUChar("tch_tp", 0);
  cfg.touchPin1 = prefs.getUChar("tch_p1", 0);
  cfg.touchPin2 = prefs.getUChar("tch_p2", 0);
  cfg.touchPin3 = prefs.getUChar("tch_p3", 0);
  cfg.touchPin4 = prefs.getUChar("tch_p4", 0);
  cfg.touchRot = prefs.getUChar("tch_rot", 0);
  cfg.mascotEmotion = prefs.getUChar("m_emo", 0);
  strlcpy(cfg.mascotPhrase, prefs.getString("m_phr", "В НОРМЕ").c_str(), sizeof(cfg.mascotPhrase));
  cfg.buzzerPin = prefs.getUChar("buz_pin", 0);
  cfg.alarmEnabled = prefs.getBool("al_en", false);
  cfg.alarmHour = prefs.getUChar("al_h", 7);
  cfg.alarmMin = prefs.getUChar("al_m", 30);
  cfg.alarmDaysMask = prefs.getUChar("al_days", 127);
  strlcpy(cfg.alarmText, prefs.getString("al_txt", "Бодрого утра!").c_str(), sizeof(cfg.alarmText));
  cfg.aiGatewayEnabled = prefs.getBool("ai_en", true);
  strlcpy(cfg.pcHostIp, prefs.getString("pc_ip", "192.168.1.100").c_str(), sizeof(cfg.pcHostIp));
  strlcpy(cfg.aiName, prefs.getString("ai_name", "Джарвис").c_str(), sizeof(cfg.aiName));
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
  cfg.sensorLightModel = prefs.getUChar("s_lmod", 0);
  cfg.sensorLightPin = prefs.getUChar("s_lpin", 0);
  cfg.sensorWindModel = prefs.getUChar("s_wmod", 0);
  cfg.sensorWindPin = prefs.getUChar("s_wpin", 0);
  cfg.sensorLiqModel = prefs.getUChar("s_qmod", 0);
  cfg.sensorLiqPin1 = prefs.getUChar("s_qp1", 0);
  cfg.sensorLiqPin2 = prefs.getUChar("s_qp2", 0);
  cfg.tankEmptyCm = prefs.getUShort("s_tcm", 100);
  cfg.sensorDs18Pin = prefs.getUChar("s_dsp", 0);
  cfg.tempOffset = prefs.getFloat("t_off", 0.0f);
  cfg.sensorSdaPin = prefs.getUChar("s_sda", 17);
  cfg.sensorSclPin = prefs.getUChar("s_scl", 18);
  cfg.loraEnabled = prefs.getBool("lora_en", true);
  cfg.loraTxEnabled = prefs.getBool("l_txen", true);
  cfg.loraUseLdo = prefs.getBool("l_ldo", false);
  cfg.loraFreq = prefs.getFloat("lora_frq", 869.075);
  cfg.loraFreqOffset = prefs.getFloat("l_foff", 0.0f);
  cfg.loraChanNum = prefs.getUChar("l_cnum", 0);
  cfg.loraCustomModem = prefs.getBool("l_cmod", false);
  cfg.loraModemPreset = prefs.getUChar("l_pre", 0);
  cfg.loraBw = prefs.getFloat("l_bw", 250.0f);
  cfg.loraSf = prefs.getUChar("l_sf", 11);
  cfg.loraCr = prefs.getUChar("l_cr", 5);
  cfg.loraRole = prefs.getUChar("l_role", 0);
  cfg.loraRebroadcast = prefs.getUChar("l_reb", 0);
  cfg.loraHopLimit = prefs.getUChar("l_hop", 3);
  cfg.loraBeaconSec = prefs.getUShort("l_bcn", 900);
  cfg.loraPosSec = prefs.getUShort("l_pos", 900);
  cfg.loraUnlicensed = prefs.getBool("l_unlic", false);
  cfg.loraOkToMqtt = prefs.getBool("l_okmq", true);
  cfg.loraChanUplink = prefs.getBool("l_cup", true);
  cfg.loraChanDownlink = prefs.getBool("l_cdn", true);
  cfg.loraTxPower = prefs.getChar("l_pwr", 20);
  cfg.loraTcxo = prefs.getUChar("l_tcxo", 1);
  cfg.loraRxBoost = prefs.getUChar("l_rxb", 2);
  cfg.loraLdro = prefs.getUChar("l_ldro", 1);
  strlcpy(cfg.nodeShortName, prefs.getString("n_name", "684c").c_str(), sizeof(cfg.nodeShortName));
  strlcpy(cfg.nodeLongName, prefs.getString("n_lname", "Meshtastic 684c").c_str(), sizeof(cfg.nodeLongName));
  strlcpy(cfg.loraChanName, prefs.getString("l_cname", "LongFast").c_str(), sizeof(cfg.loraChanName));
  strlcpy(cfg.loraChanPsk, prefs.getString("l_cpsk", "AQ==").c_str(), sizeof(cfg.loraChanPsk));
  strlcpy(cfg.loraPrivKey, prefs.getString("l_priv", "").c_str(), sizeof(cfg.loraPrivKey));
  strlcpy(cfg.loraPubKey, prefs.getString("l_pub", "").c_str(), sizeof(cfg.loraPubKey));
  cfg.loraAllowLegacyDm = prefs.getBool("l_legdm", true);
  cfg.loraCsPin = prefs.getUChar("l_cs", 8);
  cfg.loraDio1Pin = prefs.getUChar("l_dio1", 14);
  cfg.loraRstPin = prefs.getUChar("l_rst", 12);
  cfg.loraBusyPin = prefs.getUChar("l_busy", 13);
  cfg.loraSckPin = prefs.getUChar("l_sck", 9);
  cfg.loraMisoPin = prefs.getUChar("l_miso", 11);
  cfg.loraMosiPin = prefs.getUChar("l_mosi", 10);
  cfg.loraFemPwrPin = prefs.getUChar("l_fpwr", 7);
  cfg.loraFemCsdPin = prefs.getUChar("l_fcsd", 2);
  cfg.loraFemRxPin = prefs.getUChar("l_frx", 5);
  cfg.loraFemTxPin = prefs.getUChar("l_ftx", 0);
  cfg.loraVextPin = prefs.getUChar("l_vext", 36);
  cfg.mqttEnabled = prefs.getBool("mq_en", false);
  strlcpy(cfg.mqttServer, prefs.getString("mq_srv", "mqtt.meshtastic.org").c_str(), sizeof(cfg.mqttServer));
  cfg.mqttPort = prefs.getUShort("mq_prt", 1883);
  strlcpy(cfg.mqttUser, prefs.getString("mq_usr", "meshdev").c_str(), sizeof(cfg.mqttUser));
  strlcpy(cfg.mqttPass, prefs.getString("mq_pwd", "large4cats").c_str(), sizeof(cfg.mqttPass));
  strlcpy(cfg.mqttTopic, prefs.getString("mq_top", "msh/RU/#").c_str(), sizeof(cfg.mqttTopic));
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
  cfg.statusScreenEnabled = prefs.getBool("sc_stat", true);
  cfg.clockScreenEnabled = prefs.getBool("sc_clk", true);
  cfg.ntpScreenEnabled = prefs.getBool("sc_ntp", true);
  cfg.chatScreenEnabled = prefs.getBool("sc_chat", true);
  cfg.calScreenEnabled = prefs.getBool("sc_cal", true);
  cfg.ledLoraPin = prefs.getUChar("ld_lora", 35);
  cfg.ledTimerPin = prefs.getUChar("ld_tmr", 0);
  cfg.ledTempPin = prefs.getUChar("ld_tmp", 0);
  cfg.ledAlarmPin = prefs.getUChar("ld_alm", 0);
  cfg.ledNet24Pin = prefs.getUChar("ld_n24", 0);
  cfg.ledGpsPin = prefs.getUChar("ld_gps", 0);
  cfg.ledMqttPin = prefs.getUChar("ld_mqt", 0);
  cfg.rgbMode = prefs.getUChar("rgb_mod", 0);
  cfg.rgbRPin = prefs.getUChar("rgb_r", 0);
  cfg.rgbGPin = prefs.getUChar("rgb_g", 0);
  cfg.rgbBPin = prefs.getUChar("rgb_b", 0);
  cfg.usbDetectPin = prefs.getUChar("p_usb", 0);
  cfg.solarAdcPin = prefs.getUChar("p_sol", 0);
  cfg.solarMaxV = prefs.getFloat("v_sol", 6.0f);
  cfg.batAdcPin = prefs.getUChar("p_bat", 1);
  cfg.batDivMult = prefs.getFloat("m_bat", 4.9f);
  cfg.ledNormPct = prefs.getUChar("ld_nrm", 60);
  cfg.ledErrPct = prefs.getUChar("ld_err", 88);
  cfg.nightDimPct = prefs.getUChar("nt_dim", 35);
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
  prefs.putUChar("r24_mode", cfg.radio24Mode);
  prefs.putUChar("wf_pwr", cfg.wifiTxPower);
  prefs.putBool("wf_lr", cfg.wifiLongRange);
  prefs.putBool("man_car", cfg.manualCarousel);
  prefs.putBool("inv_dsp", cfg.invertDisplay);
  prefs.putUChar("lnc_btn", cfg.launcherBtnPin);
  prefs.putBool("lnc_scr", cfg.launcherScreenEnabled);
  prefs.putUChar("tch_tp", cfg.touchType);
  prefs.putUChar("tch_p1", cfg.touchPin1);
  prefs.putUChar("tch_p2", cfg.touchPin2);
  prefs.putUChar("tch_p3", cfg.touchPin3);
  prefs.putUChar("tch_p4", cfg.touchPin4);
  prefs.putUChar("tch_rot", cfg.touchRot);
  prefs.putUChar("m_emo", cfg.mascotEmotion);
  prefs.putString("m_phr", cfg.mascotPhrase);
  prefs.putUChar("buz_pin", cfg.buzzerPin);
  prefs.putBool("al_en", cfg.alarmEnabled);
  prefs.putUChar("al_h", cfg.alarmHour);
  prefs.putUChar("al_m", cfg.alarmMin);
  prefs.putUChar("al_days", cfg.alarmDaysMask);
  prefs.putString("al_txt", cfg.alarmText);
  prefs.putBool("ai_en", cfg.aiGatewayEnabled);
  prefs.putString("pc_ip", cfg.pcHostIp);
  prefs.putString("ai_name", cfg.aiName);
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
  prefs.putUChar("s_lmod", cfg.sensorLightModel);
  prefs.putUChar("s_lpin", cfg.sensorLightPin);
  prefs.putUChar("s_wmod", cfg.sensorWindModel);
  prefs.putUChar("s_wpin", cfg.sensorWindPin);
  prefs.putUChar("s_qmod", cfg.sensorLiqModel);
  prefs.putUChar("s_qp1", cfg.sensorLiqPin1);
  prefs.putUChar("s_qp2", cfg.sensorLiqPin2);
  prefs.putUShort("s_tcm", cfg.tankEmptyCm);
  prefs.putUChar("s_dsp", cfg.sensorDs18Pin);
  prefs.putFloat("t_off", cfg.tempOffset);
  prefs.putUChar("s_sda", cfg.sensorSdaPin);
  prefs.putUChar("s_scl", cfg.sensorSclPin);
  prefs.putBool("lora_en", cfg.loraEnabled);
  prefs.putBool("l_txen", cfg.loraTxEnabled);
  prefs.putBool("l_ldo", cfg.loraUseLdo);
  prefs.putFloat("lora_frq", cfg.loraFreq);
  prefs.putFloat("l_foff", cfg.loraFreqOffset);
  prefs.putUChar("l_cnum", cfg.loraChanNum);
  prefs.putBool("l_cmod", cfg.loraCustomModem);
  prefs.putUChar("l_pre", cfg.loraModemPreset);
  prefs.putFloat("l_bw", cfg.loraBw);
  prefs.putUChar("l_sf", cfg.loraSf);
  prefs.putUChar("l_cr", cfg.loraCr);
  prefs.putUChar("l_role", cfg.loraRole);
  prefs.putUChar("l_reb", cfg.loraRebroadcast);
  prefs.putUChar("l_hop", cfg.loraHopLimit);
  prefs.putUShort("l_bcn", cfg.loraBeaconSec);
  prefs.putUShort("l_pos", cfg.loraPosSec);
  prefs.putBool("l_unlic", cfg.loraUnlicensed);
  prefs.putBool("l_okmq", cfg.loraOkToMqtt);
  prefs.putBool("l_cup", cfg.loraChanUplink);
  prefs.putBool("l_cdn", cfg.loraChanDownlink);
  prefs.putChar("l_pwr", cfg.loraTxPower);
  prefs.putUChar("l_tcxo", cfg.loraTcxo);
  prefs.putUChar("l_rxb", cfg.loraRxBoost);
  prefs.putUChar("l_ldro", cfg.loraLdro);
  prefs.putString("n_name", cfg.nodeShortName);
  prefs.putString("n_lname", cfg.nodeLongName);
  prefs.putString("l_cname", cfg.loraChanName);
  prefs.putString("l_cpsk", cfg.loraChanPsk);
  prefs.putString("l_priv", cfg.loraPrivKey);
  prefs.putString("l_pub", cfg.loraPubKey);
  prefs.putBool("l_legdm", cfg.loraAllowLegacyDm);
  prefs.putUChar("l_cs", cfg.loraCsPin);
  prefs.putUChar("l_dio1", cfg.loraDio1Pin);
  prefs.putUChar("l_rst", cfg.loraRstPin);
  prefs.putUChar("l_busy", cfg.loraBusyPin);
  prefs.putUChar("l_sck", cfg.loraSckPin);
  prefs.putUChar("l_miso", cfg.loraMisoPin);
  prefs.putUChar("l_mosi", cfg.loraMosiPin);
  prefs.putUChar("l_fpwr", cfg.loraFemPwrPin);
  prefs.putUChar("l_fcsd", cfg.loraFemCsdPin);
  prefs.putUChar("l_frx", cfg.loraFemRxPin);
  prefs.putUChar("l_ftx", cfg.loraFemTxPin);
  prefs.putUChar("l_vext", cfg.loraVextPin);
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
  prefs.putBool("sc_stat", cfg.statusScreenEnabled);
  prefs.putBool("sc_clk", cfg.clockScreenEnabled);
  prefs.putBool("sc_ntp", cfg.ntpScreenEnabled);
  prefs.putBool("sc_chat", cfg.chatScreenEnabled);
  prefs.putBool("sc_cal", cfg.calScreenEnabled);
  prefs.putUChar("ld_lora", cfg.ledLoraPin);
  prefs.putUChar("ld_tmr", cfg.ledTimerPin);
  prefs.putUChar("ld_tmp", cfg.ledTempPin);
  prefs.putUChar("ld_alm", cfg.ledAlarmPin);
  prefs.putUChar("ld_n24", cfg.ledNet24Pin);
  prefs.putUChar("ld_gps", cfg.ledGpsPin);
  prefs.putUChar("ld_mqt", cfg.ledMqttPin);
  prefs.putUChar("rgb_mod", cfg.rgbMode);
  prefs.putUChar("rgb_r", cfg.rgbRPin);
  prefs.putUChar("rgb_g", cfg.rgbGPin);
  prefs.putUChar("rgb_b", cfg.rgbBPin);
  prefs.putUChar("p_usb", cfg.usbDetectPin);
  prefs.putUChar("p_sol", cfg.solarAdcPin);
  prefs.putFloat("v_sol", cfg.solarMaxV);
  prefs.putUChar("p_bat", cfg.batAdcPin);
  prefs.putFloat("m_bat", cfg.batDivMult);
  prefs.putUChar("ld_nrm", cfg.ledNormPct);
  prefs.putUChar("ld_err", cfg.ledErrPct);
  prefs.putUChar("nt_dim", cfg.nightDimPct);
  prefs.putString("l_ids", cfg.savedLoraIds);
  prefs.putBool("inv_dsp", cfg.invertDisplay);
  prefs.end();
  if (strlen(cfg.wifiSsid) > 0) saveWifiEntry(String(cfg.wifiSsid), String(cfg.wifiPass));
}
#endif
