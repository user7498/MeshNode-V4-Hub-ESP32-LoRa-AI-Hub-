#ifndef CONFIG_H
#define CONFIG_H
#include <Arduino.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <FFat.h>
#include <esp_chip_info.h>

static bool isFfatActive = false;

inline fs::FS* getFlashFs() {
  static fs::FS* activeFs = nullptr;
  if (activeFs) return activeFs;
  if (LittleFS.begin(false)) { activeFs = &LittleFS; isFfatActive = false; return activeFs; }
  if (FFat.begin(true))      { activeFs = &FFat;     isFfatActive = true;  return activeFs; }
  if (LittleFS.begin(true))  { activeFs = &LittleFS; isFfatActive = false; return activeFs; }
  return nullptr;
}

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
#define DEFAULT_WIFI_SSID ""
#define DEFAULT_WIFI_PASS ""
struct LoraNodeData {
  String id;
  String shortName;
  String longName;
  String aliasName;
  String via;
  float temp = NAN;
  float hum = NAN;
  float press = NAN;
  float wind = NAN;
  int windDir = -1;
  float light = NAN;
  float liquid = NAN;
  float gasRes = NAN;
  int iaq = -1;
  int co2 = -1;
  int pm25 = -1;
  int rssi = 0;
  float snr = 0.0f;
  int batPct = -1;
  float batVolts = 0.0f;
  double lat = 0.0;
  double lon = 0.0;
  int32_t alt = 0;
  uint8_t role = 0;
  uint8_t hwModel = 0;
  char fwVer[SZ_16] = "";
  char hwStr[SZ_32] = "";
  int8_t hopsAway = -1;
  bool isHidden = false;
  bool isFavorite = false;
  bool isMuted = false;
  bool isIgnored = false;
  String note = "";
  bool hasPubKey = false;
  uint8_t pubKey[32];
  unsigned long lastSeen = 0;
  uint32_t lastSeenEpoch = 0;
  bool isImported = false;
  unsigned long lastMeteoMs = 0;
  unsigned long lastNameReqMs = 0;
  unsigned long lastTelReqMs = 0;
  unsigned long lastRelayTxtMs = 0;
  unsigned long lastIpPollMs = 0;
  uint32_t ipNodeNum = 0;
  uint8_t ipProtoType = 0;
  char ipEngineName[SZ_32] = "";
  char ipEndpoint[SZ_64] = "";
  char ipMac[20] = "";
  char ipNetName[SZ_32] = "";
  bool selectedForScreen = false;
  uint8_t bridgeMode = 0;
  uint8_t zoneTag = 0;
};

struct ChatMessage {
  uint32_t msgId;
  String peerId;
  String sender;
  String text;
  String timeStr;
  String fullDateStr;
  String reactions;
  bool isIncomingLora;
  uint8_t viaMask; // бит 1=L1(869), 2=M1, 4=M2, 8=M3, 16=L2(433)
};

struct ExtI2cSlot {
  uint8_t model = 0; // 0=Выкл, 1=SHT31(0x44), 2=SHT31(0x45), 3=SHT40/45(0x44), 4=BME280(0x76), 5=BME280(0x77)
  char alias[SZ_16] = "";
  uint8_t zone = 2; // 0=Нет, 1=(дом), 2=(улица), 3=(внутри), 4=(снаружи), 5=(авто)
  bool onScreen = false;
  bool toLora = false;
};

struct WeatherSrcSlot {
  uint8_t provider = 0; // 0=Open-Meteo, 1=Yandex, 2=Google/WeatherAPI, 3=MSN, 4=Gismeteo, 5=Custom URL
  char city[SZ_32] = "Москва";
  char apiKey[SZ_128] = "";
  double lat = 55.7558;
  double lon = 37.6173;
  bool useGps = false;
  bool onScreen = true;
  float temp = NAN;
  float hum = NAN;
  float press = NAN;
  float windSpd = NAN;
  int windDir = -1;
  int wCode = -1;
  bool ok = false;
};

struct AutoConfig {
  uint8_t powerType = 0; // 0=ДВС, 1=EV-Мозг
  uint8_t canMode = 0, canPin1 = 0, canPin2 = 0;
  uint16_t canSpeed = 500;
  uint8_t tempEngPin = 0, tempCabPin = 0;
  uint8_t rpmPin = 0, cylCount = 4, speedPin = 0;
  uint16_t speedPpm = 600;
  uint8_t fuelPin = 0, fuelMode = 0;
  uint16_t fuelTankL = 50, fuelR0 = 10, fuelR50 = 150, fuelR100 = 330;
  float fuelBaseL100 = 8.5f;
  uint8_t fuelFlapMotPin = 0, fuelFlapSwPin = 0;
  uint8_t pAccPin = 0, pIgnPin = 0, pBatPin = 0, pGenPin = 0, pPcPin = 0, pHub5vPin = 0;
  float pDivMult = 5.70f, pGenThr = 13.3f;
  uint8_t starterLockPin = 0, sirenPin = 0, drlPin = 0;
  uint8_t rfidCsPin = 0, rfidIrqPin = 0;
  char rfidUids[SZ_128] = "";
  uint8_t remoteMode = 0, remotePin = 0;
  char remoteMac[SZ_32] = "", remotePass[SZ_32] = "";
  bool remoteParanoid = false;
  uint8_t doorSwMode = 0, doorFlPin = 0, doorFrPin = 0, doorRlPin = 0, doorRrPin = 0, hoodSwPin = 0, trunkSwPin = 0;
  uint8_t czType = 0, czOpenPin = 0, czClosePin = 0, czStatPin = 0, cz5wPin = 0, trunkMotPin = 0, hoodMotPin = 0;
  uint8_t seatDrvPin = 0, seatPasPin = 0, beltDrvPin = 0, beltPasPin = 0;
  uint8_t liqOilPin = 0, liqCoolPin = 0, liqWashPin = 0;
  uint8_t revSwPin = 0, sonarTrigPin = 0, sonarEchoPin = 0, buzCabPin = 0, buzRevPin = 0;
  uint8_t cam1Mode = 0, cam1Pin = 0, cam2Mode = 0, cam2Pin = 0, cam2Fps = 15;
  uint8_t dashRole = 0, dashSkin = 0, dashLayout = 0, srcSpeed = 0, srcRpm = 0, srcFuel = 0;
  uint8_t gearMode = 0, gearRPin = 0, gearNPin = 0, gear1Pin = 0, gear2Pin = 0, gear3Pin = 0, gear4Pin = 0, gear5Pin = 0, gear6Pin = 0;
  uint8_t dashMosi = 0, dashSclk = 0, dashDc = 0, dashBl = 0;
  uint8_t scrChip[5] = {0}, scrCs[5] = {0}, scrRole[5] = {1, 2, 3, 4, 5};
  uint8_t evGas1Pin = 0, evGas2Pin = 0, evPwmPin = 0, evBrakePin = 0, evPrndPin = 0;
  uint8_t evContPrePin = 0, evContMainPin = 0, evDcdcPin = 0, evPumpPin = 0, evChgLockPin = 0;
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
  uint8_t uiLang;
  uint8_t radio24Mode;
  uint8_t wifiTxPower;
  bool wifiLongRange;
  bool manualCarousel;
  bool manualClockMode;
  uint8_t manualClockRetMin;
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
  uint8_t extI2cSda;
  uint8_t extI2cScl;
  ExtI2cSlot extSens[4];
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
  uint8_t extDispColors;
  uint8_t mapCropShape;
  uint8_t mapSnapZoom;
  uint8_t proxyType;
  char proxyHost[48];
  uint16_t proxyPort;
  char proxyUser[24];
  char proxyPass[24];
  bool wifiSlideEnabled;
  bool batSlideEnabled;
  bool nodesListSlideEnabled;
  bool loraInfoSlideEnabled;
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
  bool btn5Mode;
  uint8_t prgExtPin;
  uint8_t menuBtnPin;
  uint8_t upBtnPin;
  uint8_t downBtnPin;
  bool cleanBootMode;
  uint8_t cleanSelIdx;
  uint16_t carouselSec;
  bool faceScreenEnabled;
  bool statusScreenEnabled;
  bool clockScreenEnabled;
  bool ntpScreenEnabled;
  bool chatScreenEnabled;
  bool calScreenEnabled;
  bool analogClockScreenEnabled;
  bool analogSecHand;
  uint8_t analogShape;
  uint8_t analogBoxPos;
  uint8_t analogSkin;
  uint8_t analogTopFmt;
  uint8_t analogBotFmt;
  uint8_t analogLeftFmt;
  uint8_t analogRightFmt;
  bool matrixStatusScreenEnabled;
  bool mapScreenEnabled;
  double mapSnapLat;
  double mapSnapLon;
  uint16_t mapSnapScaleM;
  bool radarScreenEnabled;
  uint16_t radarScaleM;
  uint8_t radarFilter;
  char radarTargetId[SZ_16];
  uint8_t compassModel;
  float magDeclination;
  int16_t magMountOffset;
  bool extBatEnabled;
  uint8_t extBatAdcPin;
  float extBatDivMult;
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
  uint8_t batProfile;
  float batCustomMin;
  float batCustomMax;
  uint8_t ledNormPct;
  uint8_t ledErrPct;
  uint8_t nightDimPct;
  char savedLoraIds[SZ_256];
  char relayLoraIds[SZ_256];
  uint16_t enabledModulesMask;
  bool pca9685Enabled;
  bool mcp23017Enabled;
  uint8_t ledWifiPin;
  uint8_t ledBlePin;
  uint8_t ledUsbPin;
  uint8_t ledChgPin;
  uint8_t ledBatPin;
  uint8_t ledAiPin;
  uint8_t ledNetPin;
  uint8_t ledExtBatPin;
  uint8_t ledSolarPin;
  uint8_t ledPin2[14];
  uint8_t ledPol[14];
  uint8_t solarMode;
  float solarLuxMult;
  char hwPresetId[SZ_16];
  uint8_t relayPins[8];
  char relayNames[8][SZ_16];
  uint8_t relayModes[8];
  bool relayInv[8];
  uint16_t tftCropX;
  uint16_t tftCropY;
  uint16_t tftCropW;
  uint16_t tftCropH;
  uint8_t tftZoomPct;
  uint8_t intOledSleepMode;
  uint8_t weatherZone;
  uint8_t i2sBclkPin;
  uint8_t i2sLrcPin;
  uint8_t i2sDinPin;
  uint8_t audioVolPct;
  uint8_t volAlarmPct;
  uint8_t volSysPct;
  uint8_t volAiPct;
  uint8_t volMusicPct;
  bool deepSleepEnabled;
  uint16_t deepSleepSec;
  uint8_t sdCsPin;
  bool guestPortalEnabled;
  char adminKey[SZ_32];
  int8_t adminRssiMin;
  AutoConfig car;
  uint16_t loraTelMin;
  bool ipAutoPollEnabled;
  uint8_t ipAutoPollMin;
  bool netWeatherSlideEnabled;
  bool radarMapBg;
  // DTN-архив (Store-and-Forward) и 3-й / 2-й брокеры MQTT
  uint16_t dtnKeepDays;       // 0 = бессрочно, 1..1095 дней (до 3 лет)
  bool dtnAutoSyncMeet;       // Автосинхронизация спула при появлении ноды в зоне видимости
  bool mqtt2Enabled;
  bool mqtt2BridgeLora;
  char mqtt2Server[SZ_64];
  uint16_t mqtt2Port;
  char mqtt2User[SZ_32];
  char mqtt2Pass[SZ_32];
  char mqtt2Topic[SZ_64];
  uint8_t mqtt3Mode;          // 0=Выкл, 1=Клиент внешнего ESP-хаба, 2=Встроенный мини-брокер (TCP:1883 + Failover)
  bool mqtt3BridgeLora;
  bool mqtt3FailoverPrimary;  // Подменять недоступные MQ1/MQ2 в островном режиме (интранет/AP)
  char mqtt3Server[SZ_64];
  uint16_t mqtt3Port;
  char mqtt3User[SZ_32];
  char mqtt3Pass[SZ_32];
  char mqtt3Topic[SZ_64];
  // Проводная сеть (W5500 Ethernet по SPI-1 + USB Type-C / OTG шлюз)
  uint8_t wiredNetMode;       // 0=Выкл, 1=Авто (W5500 -> USB-OTG -> Wi-Fi), 2=Только W5500, 3=Только USB-OTG/Serial
  uint8_t ethCsPin;
  uint8_t ethIntPin;
  uint8_t ethRstPin;
  uint8_t usbNetMode;         // 0=USB Serial/DTN мост, 1=USB-OTG CDC-ECM/NCM (только ESP32-S3)
  // Второй радиомодуль LoRa #2 (например 433 МГц / E22-400M / SX1262 / SX1278)
  bool lora2Enabled;
  bool lora2TxEnabled;
  bool lora2UseLdo;
  bool loraDualBridge;        // Междиапазонный мост LoRa #1 <-> LoRa #2
  uint8_t lora1ChipType;      // 0=Нет (Выкл), 1=SX1262, 2=E22-400M, 3=SX1278
  uint8_t lora2ChipType;      // 0=Нет (Выкл), 1=SX1262, 2=E22-400M, 3=SX1278
  uint8_t lora2Role;
  uint8_t lora2Rebroadcast;
  uint16_t lora2BeaconSec;
  uint16_t lora2PosSec;
  uint16_t lora2TelMin;
  char lora2ChanName[SZ_32];
  char lora2ChanPsk[SZ_64];
  bool lora2ChanUplink;
  bool lora2ChanDownlink;
  bool lora2OkToMqtt;
  float lora2Freq;
  float lora2FreqOffset;
  uint8_t lora2ChanNum;
  bool lora2CustomModem;
  uint8_t lora2ModemPreset;
  float lora2Bw;
  uint8_t lora2Sf;
  uint8_t lora2Cr;
  int8_t lora2TxPower;
  uint8_t lora2Tcxo;
  uint8_t lora2RxBoost;
  uint8_t lora2Ldro;
  uint8_t lora2CsPin;
  uint8_t lora2Dio1Pin;
  uint8_t lora2RstPin;
  uint8_t lora2BusyPin;
  uint8_t lora2SckPin;
  uint8_t lora2MisoPin;
  uint8_t lora2MosiPin;
  uint8_t lora2FemPwrPin;
  uint8_t lora2FemCsdPin;
  uint8_t lora2FemRxPin;
  uint8_t lora2FemTxPin;
};

struct SystemState {
  unsigned long ledLoraFlashUntil = 0;
  unsigned long ledLoraTxFlashUntil = 0;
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
  bool hasInternet = false;
  unsigned long lastNtpOkMs = 0;
  unsigned long batDischStartMs = 0;
  unsigned long batChgStartMs = 0;
  unsigned long batFullReachedMs = 0;
  int batDischStartPct = -1;
  unsigned long net24ConnStartMs = 0;
  bool prevNet24Connected = false;
  bool prevExtPwrPresent = false;
  uint8_t loraAirUtilPct = 0;
  uint32_t prevLoraPktSum = 0;
  bool bleClientConnected = false;
  String blePeerName = "";
  String blePeerMac = "";
  int bleRssi = 0;
  unsigned long bleAdvUntilMs = 0;
  bool mqttConnected = false;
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
  float extTemp[4] = {NAN, NAN, NAN, NAN};
  float extHum[4] = {NAN, NAN, NAN, NAN};
  float extPress[4] = {NAN, NAN, NAN, NAN};
  unsigned long extLastMs[4] = {0, 0, 0, 0};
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
  unsigned long tftCalibUntilMs = 0;
  unsigned long intOledWakeUntilMs = 0;
  unsigned long lastAiPollMs = 0;
  String pendingAiAsk = "";
  unsigned long adminUnlockedUntilMs = 0;
  uint32_t relayPulseEndMs[8] = {0};
  bool relayStates[8] = {false};
   uint16_t tvLinkPin = 0;
  bool tvChatPaused = false;
  bool tvOnlyBangCmd = false;
  bool tvEmoLocked = false;
  uint8_t timeSrcAuto = 0;
  uint8_t timeSrcManual = 0;
  time_t loraEpoch = 0;
  unsigned long lastLoraSyncMs = 0;
  bool ds3231Present = false;
  time_t rtcEpoch = 0;
  unsigned long lastRtcSyncMs = 0;
  float extBatVolts = 0.0f;
  float curHeadingDeg = 0.0f;
  bool headingValid = false;
  uint8_t manualSubStep = 0;
  unsigned long manualSubSwitchMs = 0;
  unsigned long manualLeaveClockMs = 0;
  bool oledManualSleep = false;
  std::vector<WeatherSrcSlot> weatherSrc;
  bool mqtt2Connected = false;
  bool mqtt3Connected = false;
  uint16_t localBrokerClients = 0;
  bool ethConnected = false;
  bool usbNetConnected = false;
  uint32_t dtnPendingMq1 = 0;
  uint32_t dtnPendingMq2 = 0;
  uint32_t dtnPendingMq3 = 0;
  String lora2Debug = "OFF";
  uint32_t lora2RxCount = 0;
  uint32_t lora2TxCount = 0;
  String chipModel = "ESP32";
  bool hasHwWifi = true;
  bool hasHwBle = true;
  uint8_t volOsdMode = 0;
  uint8_t volOsdChan = 0;
  unsigned long volOsdUntilMs = 0;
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

inline void logErrorFile(const String &tag, const String &msg) {
  extern time_t getActiveLocalTime();
  time_t loc = getActiveLocalTime();
  char tBuf[SZ_32];
  if (loc > 0) {
    struct tm ti; gmtime_r(&loc, &ti);
    snprintf(tBuf, sizeof(tBuf), "%04d-%02d-%02d %02d:%02d:%02d | %.1fs", ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday, ti.tm_hour, ti.tm_min, ti.tm_sec, millis() / 1000.0f);
  } else {
    snprintf(tBuf, sizeof(tBuf), "UPTIME %.1fs", millis() / 1000.0f);
  }
  String line = "[" + String(tBuf) + "] [" + tag + "] " + msg;
  Serial.println("[ERR-LOG] " + line);
  fs::FS* fs = getFlashFs();
  if (fs) {
    if (fs->exists("/error.log")) {
      File chk = fs->open("/error.log", FILE_READ);
      size_t sz = chk ? chk.size() : 0;
      if (chk) chk.close();
      if (sz > 16384) {
        if (fs->exists("/error.old")) fs->remove("/error.old");
        fs->rename("/error.log", "/error.old");
      }
    }
    File ef = fs->open("/error.log", FILE_APPEND);
    if (ef) { ef.println(line); ef.close(); }
  }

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
  if (tag == "ERR" || tag == "PANIC" || msg.indexOf("сбой") >= 0 || msg.indexOf("Ошибка") >= 0) {
    logErrorFile(tag, msg);
  }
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

inline String getBoardModelLabel() {
  String p = String(cfg.hwPresetId); p.trim();
  if (p == "v43") return "Heltec LoRa 32 V4.3";
  if (p == "v42") return "Heltec LoRa 32 V4.2";
  if (p == "v3")  return "Heltec LoRa 32 V3";
  if (p == "c3")  return "ESP32-C3 + E22";
  if (p == "s3m") return "ESP32-S3 Mini + E22";
  if (p == "cls") return "ESP32 Classic";
  if (p == "clse") return "ESP32 Classic + E22";
  if (cfg.loraCsPin == 8 && cfg.loraDio1Pin == 14 && cfg.loraRstPin == 12 && cfg.loraBusyPin == 13) {
    if (cfg.loraFemPwrPin == 7 && cfg.loraFemTxPin == 46) return "Heltec LoRa 32 V4.2";
    if (cfg.loraFemPwrPin == 7) return "Heltec LoRa 32 V4.3";
    return "Heltec LoRa 32 V3";
  }
  if (cfg.loraCsPin == 7 && cfg.loraDio1Pin == 3) return "DIY C3 + E22";
  return cfg.loraEnabled ? "Faketec / DIY LoRa" : "Clean Board";
}

inline void detectChipCaps() {
  esp_chip_info_t info;
  esp_chip_info(&info);
  state.chipModel = String(ESP.getChipModel());
  state.hasHwWifi = ((info.features & CHIP_FEATURE_WIFI_BGN) != 0);
  state.hasHwBle  = ((info.features & CHIP_FEATURE_BLE) != 0);
}

void saveConfig();
void loadConfig() {
  detectChipCaps();
  prefs.begin("mesh_ai_hub", true);
  strlcpy(cfg.wifiSsid, prefs.getString("w_ssid", DEFAULT_WIFI_SSID).c_str(), sizeof(cfg.wifiSsid));
  strlcpy(cfg.wifiPass, prefs.getString("w_pass", DEFAULT_WIFI_PASS).c_str(), sizeof(cfg.wifiPass));
  strlcpy(cfg.apSsid, prefs.getString("ap_ssid", "Meshtastic-District").c_str(), sizeof(cfg.apSsid));
  strlcpy(cfg.apPass, prefs.getString("ap_pass", "12345678").c_str(), sizeof(cfg.apPass));
  strlcpy(cfg.ntpPool, prefs.getString("ntp_pool", "ru.pool.ntp.org, ntp.ix.ru, pool.ntp.org").c_str(), sizeof(cfg.ntpPool));
  cfg.gmtOffsetSec = prefs.getInt("gmt_off", 10800);
  cfg.ntpServerEnabled = prefs.getBool("ntp_srv", true);
  cfg.imperialUnits = prefs.getBool("imp_u", false);
  cfg.uiLang = prefs.getUChar("ui_lang", 0);
  cfg.radio24Mode = prefs.getUChar("r24_mode", 0);
  cfg.wifiTxPower = prefs.getUChar("wf_pwr", 1);
  if (cfg.wifiTxPower > 2) cfg.wifiTxPower = 1;
  cfg.wifiLongRange = prefs.getBool("wf_lr", false);
  cfg.manualCarousel = prefs.getBool("man_car2", false);
  cfg.manualClockMode = prefs.getBool("man_clk", true);
  cfg.manualClockRetMin = prefs.getUChar("man_cret", 2);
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
   cfg.gpsEnabled = prefs.getBool("gps_en", false);
  cfg.gpsPwrPin = prefs.getUChar("gps_pwr", 0);
  cfg.gpsRxPin = prefs.getUChar("gps_rx", 0);
  cfg.gpsTxPin = prefs.getUChar("gps_tx", 0);
  cfg.gpsBaud = prefs.getUInt("gps_baud", 9600);
  cfg.coordSource = prefs.getUChar("c_src", 2);
  cfg.fixedLat = prefs.getDouble("f_lat", 55.1711);
  cfg.fixedLon = prefs.getDouble("f_lon", 59.6508);
  cfg.fixedAlt = prefs.getFloat("f_alt", 400.0);
  cfg.sensorBaroModel = prefs.getUChar("s_baro", 0);
  cfg.sensorHumModel = prefs.getUChar("s_hum", 0);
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
  cfg.sensorSdaPin = prefs.getUChar("s_sda", 0);
  cfg.sensorSclPin = prefs.getUChar("s_scl", 0);
  cfg.extI2cSda = prefs.getUChar("es_sda", 0);
  cfg.extI2cScl = prefs.getUChar("es_scl", 0);
  for (int i = 0; i < 4; i++) {
    String p = "es" + String(i);
    cfg.extSens[i].model = prefs.getUChar((p + "m").c_str(), 0);
    strlcpy(cfg.extSens[i].alias, prefs.getString((p + "a").c_str(), "").c_str(), SZ_16);
    cfg.extSens[i].zone = prefs.getUChar((p + "z").c_str(), 2);
    cfg.extSens[i].onScreen = prefs.getBool((p + "s").c_str(), false);
    cfg.extSens[i].toLora = prefs.getBool((p + "l").c_str(), false);
  }
  cfg.loraEnabled = prefs.getBool("lora_en", false);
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
  cfg.loraBeaconSec = prefs.getUShort("l_bcn", 3600);
  cfg.loraPosSec = prefs.getUShort("l_pos", 3600);
  cfg.loraUnlicensed = prefs.getBool("l_unlic", false);
  cfg.ipAutoPollEnabled = prefs.getBool("ip_apen", true);
  cfg.ipAutoPollMin = constrain(prefs.getUChar("ip_apmin", 4), 1, 99);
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
   cfg.loraCsPin = prefs.getUChar("l_cs", 0);
  cfg.loraDio1Pin = prefs.getUChar("l_dio1", 0);
  cfg.loraRstPin = prefs.getUChar("l_rst", 0);
  cfg.loraBusyPin = prefs.getUChar("l_busy", 0);
  cfg.loraSckPin = prefs.getUChar("l_sck", 0);
  cfg.loraMisoPin = prefs.getUChar("l_miso", 0);
  cfg.loraMosiPin = prefs.getUChar("l_mosi", 0);
  cfg.loraFemPwrPin = prefs.getUChar("l_fpwr", 0);
  cfg.loraFemCsdPin = prefs.getUChar("l_fcsd", 0);
  cfg.loraFemRxPin = prefs.getUChar("l_frx", 0);
  cfg.loraFemTxPin = prefs.getUChar("l_ftx", 0);
  cfg.loraVextPin = prefs.getUChar("l_vext", 0);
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
  cfg.extDispBus = prefs.getUChar("ed_bus", 0);
  cfg.extDispChip = prefs.getUChar("ed_chip", 0);
  cfg.extDispColors = prefs.getUChar("ed_col", 3);
  cfg.mapCropShape = prefs.getUChar("mp_shp", 0);
  cfg.mapSnapZoom = prefs.getUChar("mp_zm", 0);
  cfg.proxyType = prefs.getUChar("prx_tp", 0);
  strlcpy(cfg.proxyHost, prefs.getString("prx_hst", "").c_str(), sizeof(cfg.proxyHost));
  cfg.proxyPort = prefs.getUShort("prx_prt", 1080);
  strlcpy(cfg.proxyUser, prefs.getString("prx_usr", "").c_str(), sizeof(cfg.proxyUser));
  strlcpy(cfg.proxyPass, prefs.getString("prx_pwd", "").c_str(), sizeof(cfg.proxyPass));
  cfg.wifiSlideEnabled = prefs.getBool("sl_wifi", true);
  cfg.batSlideEnabled = prefs.getBool("sl_bat", true);
  cfg.nodesListSlideEnabled = prefs.getBool("sl_ndlst", true);
  cfg.loraInfoSlideEnabled = prefs.getBool("sl_linfo", true);
  cfg.extDispW = prefs.getUShort("ed_w", 128);
  cfg.extDispH = prefs.getUShort("ed_h", 64);
  cfg.extDispBrightness = prefs.getUChar("ed_br", 220);
  cfg.extDispSdaMosi = prefs.getUChar("ed_mosi", 0);
  cfg.extDispSclSclk = prefs.getUChar("ed_sclk", 0);
  cfg.extDispCs = prefs.getUChar("ed_cs", 0);
  cfg.extDispDc = prefs.getUChar("ed_dc", 0);
  cfg.extDispRst = prefs.getUChar("ed_rst", 0);
  cfg.extDispBl = prefs.getUChar("ed_bl", 0);
#if CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32C6 || CONFIG_IDF_TARGET_ESP32H2
  uint8_t defPrg = 9;
#else
  uint8_t defPrg = 0;
#endif
  cfg.btnPin = prefs.getUChar("btn_pin", defPrg);
  cfg.btn5Mode = prefs.getBool("btn5_md", false);
  cfg.prgExtPin = prefs.getUChar("prg_ext", 0);
  cfg.menuBtnPin = prefs.getUChar("menu_btn", 0);
  cfg.upBtnPin = prefs.getUChar("up_btn", 0);
  cfg.downBtnPin = prefs.getUChar("down_btn", 0);
  cfg.cleanBootMode = prefs.getBool("cln_bt", false);
  cfg.cleanSelIdx = prefs.getUChar("cln_sel", 0);
  cfg.carouselSec = prefs.getUShort("car_sec", 0);
  cfg.faceScreenEnabled = prefs.getBool("sc_face", true);
  cfg.statusScreenEnabled = prefs.getBool("sc_stat", true);
  cfg.clockScreenEnabled = prefs.getBool("sc_clk", true);
  cfg.ntpScreenEnabled = prefs.getBool("sc_ntp", true);
  cfg.chatScreenEnabled = prefs.getBool("sc_chat", true);
  cfg.calScreenEnabled = prefs.getBool("sc_cal", true);
  cfg.analogClockScreenEnabled = prefs.getBool("sc_aclk", true);
  cfg.analogSecHand = prefs.getBool("ac_sec", true);
  cfg.analogSkin = prefs.getUChar("ac_skin", 0);
  cfg.analogShape = prefs.getUChar("ac_shp", 0);
  cfg.analogBoxPos = prefs.getUChar("ac_bpos", 1);
  cfg.analogTopFmt = prefs.getUChar("ac_top", 0);
  cfg.analogBotFmt = prefs.getUChar("ac_bot", 0);
  cfg.analogLeftFmt = prefs.getUChar("ac_lft", 2);
  cfg.analogRightFmt = prefs.getUChar("ac_rgt", 3);
  cfg.netWeatherSlideEnabled = prefs.getBool("sc_nwet", true);
  cfg.radarMapBg = prefs.getBool("rad_mbg", false);
  cfg.dtnKeepDays = prefs.getUShort("dtn_days", 90);
  cfg.dtnAutoSyncMeet = prefs.getBool("dtn_sync", true);
  cfg.mqtt2Enabled = prefs.getBool("mq2_en", false);
  cfg.mqtt2BridgeLora = prefs.getBool("mq2_br", true);
  strlcpy(cfg.mqtt2Server, prefs.getString("mq2_srv", "mqtt.meshtastic.org").c_str(), sizeof(cfg.mqtt2Server));
  cfg.mqtt2Port = prefs.getUShort("mq2_prt", 1883);
  strlcpy(cfg.mqtt2User, prefs.getString("mq2_usr", "meshdev").c_str(), sizeof(cfg.mqtt2User));
  strlcpy(cfg.mqtt2Pass, prefs.getString("mq2_pas", "large4cats").c_str(), sizeof(cfg.mqtt2Pass));
  strlcpy(cfg.mqtt2Topic, prefs.getString("mq2_top", "msh/RU/#").c_str(), sizeof(cfg.mqtt2Topic));
  cfg.mqtt3Mode = prefs.getUChar("mq3_md", 0);
  cfg.mqtt3BridgeLora = prefs.getBool("mq3_br", true);
  cfg.mqtt3FailoverPrimary = prefs.getBool("mq3_fo", true);
  strlcpy(cfg.mqtt3Server, prefs.getString("mq3_srv", "").c_str(), sizeof(cfg.mqtt3Server));
  cfg.mqtt3Port = prefs.getUShort("mq3_prt", 1883);
  strlcpy(cfg.mqtt3User, prefs.getString("mq3_usr", "meshdev").c_str(), sizeof(cfg.mqtt3User));
  strlcpy(cfg.mqtt3Pass, prefs.getString("mq3_pas", "large4cats").c_str(), sizeof(cfg.mqtt3Pass));
  strlcpy(cfg.mqtt3Topic, prefs.getString("mq3_top", "msh/RU/#").c_str(), sizeof(cfg.mqtt3Topic));
  cfg.wiredNetMode = prefs.getUChar("wn_md", 0);
  cfg.ethCsPin = prefs.getUChar("eth_cs", 0);
  cfg.ethIntPin = prefs.getUChar("eth_int", 0);
  cfg.ethRstPin = prefs.getUChar("eth_rst", 0);
  cfg.usbNetMode = prefs.getUChar("usb_net", 0);
  cfg.lora2Enabled = prefs.getBool("l2_en", false);
  cfg.lora2TxEnabled = prefs.getBool("l2_txen", true);
  cfg.lora2UseLdo = prefs.getBool("l2_ldo", false);
  cfg.loraDualBridge = prefs.getBool("l_dbr", true);
  cfg.lora1ChipType = prefs.getUChar("l1_chip", 1);
  cfg.lora2ChipType = prefs.getUChar("l2_chip", 0);
  cfg.lora2Role = prefs.getUChar("l2_role", 0);
  cfg.lora2Rebroadcast = prefs.getUChar("l2_reb", 0);
  cfg.lora2BeaconSec = prefs.getUShort("l2_bcn", 3600);
  cfg.lora2PosSec = prefs.getUShort("l2_pos", 3600);
  cfg.lora2TelMin = prefs.getUShort("l2_tmin", 0);
  strlcpy(cfg.lora2ChanName, prefs.getString("l2_cname", "LongFast").c_str(), sizeof(cfg.lora2ChanName));
  strlcpy(cfg.lora2ChanPsk, prefs.getString("l2_cpsk", "AQ==").c_str(), sizeof(cfg.lora2ChanPsk));
  cfg.lora2ChanUplink = prefs.getBool("l2_cupl", true);
  cfg.lora2ChanDownlink = prefs.getBool("l2_cdwl", true);
  cfg.lora2OkToMqtt = prefs.getBool("l2_okmq", true);
  cfg.lora2Freq = prefs.getFloat("l2_frq", 433.075f);
  cfg.lora2FreqOffset = prefs.getFloat("l2_foff", 0.0f);
  cfg.lora2ChanNum = prefs.getUChar("l2_cnum", 0);
  cfg.lora2CustomModem = prefs.getBool("l2_cmod", false);
  cfg.lora2ModemPreset = prefs.getUChar("l2_pre", 0);
  cfg.lora2Bw = prefs.getFloat("l2_bw", 250.0f);
  cfg.lora2Sf = prefs.getUChar("l2_sf", 11);
  cfg.lora2Cr = prefs.getUChar("l2_cr", 5);
  cfg.lora2TxPower = prefs.getChar("l2_pwr", 20);
  cfg.lora2Tcxo = prefs.getUChar("l2_tcxo", 1);
  cfg.lora2RxBoost = prefs.getUChar("l2_rxb", 2);
  cfg.lora2Ldro = prefs.getUChar("l2_ldro", 1);
  cfg.lora2CsPin = prefs.getUChar("l2_cs", 0);
  cfg.lora2Dio1Pin = prefs.getUChar("l2_dio1", 0);
  cfg.lora2RstPin = prefs.getUChar("l2_rst", 0);
  cfg.lora2BusyPin = prefs.getUChar("l2_busy", 0);
  cfg.lora2SckPin = prefs.getUChar("l2_sck", 0);
  cfg.lora2MisoPin = prefs.getUChar("l2_miso", 0);
  cfg.lora2MosiPin = prefs.getUChar("l2_mosi", 0);
  cfg.lora2FemPwrPin = prefs.getUChar("l2_fpwr", 0);
  cfg.lora2FemCsdPin = prefs.getUChar("l2_fcsd", 0);
  cfg.lora2FemRxPin = prefs.getUChar("l2_frx", 0);
  cfg.lora2FemTxPin = prefs.getUChar("l2_ftx", 0);
  cfg.matrixStatusScreenEnabled = prefs.getBool("sc_mtx34", true);
  cfg.mapScreenEnabled = prefs.getBool("sc_map", false);
  cfg.mapSnapLat = prefs.getDouble("mp_lat", 0.0);
  cfg.mapSnapLon = prefs.getDouble("mp_lon", 0.0);
  cfg.mapSnapScaleM = prefs.getUShort("mp_sc", 200);
  cfg.radarScreenEnabled = prefs.getBool("sc_rad", false);
  cfg.radarScaleM = prefs.getUShort("rad_sc", 1000);
  cfg.radarFilter = prefs.getUChar("rad_flt", 0);
  strlcpy(cfg.radarTargetId, prefs.getString("rad_tgt", "").c_str(), sizeof(cfg.radarTargetId));
  cfg.compassModel = prefs.getUChar("cmp_mod", 0);
  cfg.magDeclination = prefs.getFloat("mag_dec", 0.0f);
  cfg.magMountOffset = prefs.getShort("mag_off", 0);
  cfg.extBatEnabled = prefs.getBool("ebat_en", false);
  cfg.extBatAdcPin = prefs.getUChar("ebat_p", 0);
  cfg.extBatDivMult = prefs.getFloat("ebat_m", 5.70f);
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
  cfg.batAdcPin = prefs.getUChar("p_bat", 0);
  cfg.batDivMult = prefs.getFloat("m_bat", 4.9f);
  cfg.batProfile = prefs.getUChar("b_prof", 0);
  cfg.batCustomMin = prefs.getFloat("b_vmin", 3.25f);
  cfg.batCustomMax = prefs.getFloat("b_vmax", 4.20f);
  cfg.ledNormPct = prefs.getUChar("ld_nrm", 60);
  cfg.ledErrPct = prefs.getUChar("ld_err", 88);
  cfg.nightDimPct = prefs.getUChar("nt_dim", 35);
  strlcpy(cfg.savedLoraIds, prefs.getString("l_ids", "").c_str(), sizeof(cfg.savedLoraIds));
  strlcpy(cfg.relayLoraIds, prefs.getString("r_ids", "").c_str(), sizeof(cfg.relayLoraIds));
  cfg.enabledModulesMask = prefs.getUShort("mod_msk", 0);
  cfg.pca9685Enabled = prefs.getBool("pca_en", false);
  cfg.mcp23017Enabled = prefs.getBool("mcp_en", false);
  cfg.ledWifiPin = prefs.getUChar("ld_wf", 0);
  cfg.ledBlePin = prefs.getUChar("ld_bl", 0);
  cfg.ledUsbPin = prefs.getUChar("ld_usb", 0);
  cfg.ledChgPin = prefs.getUChar("ld_chg", 0);
  cfg.ledBatPin = prefs.getUChar("ld_bat", 0);
  cfg.ledAiPin = prefs.getUChar("ld_ai", 0);
  cfg.ledNetPin = prefs.getUChar("ld_net", 0);
  cfg.ledExtBatPin = prefs.getUChar("ld_ebat", 0);
  cfg.ledSolarPin = prefs.getUChar("ld_sol", 0);
  for (int i = 0; i < 14; i++) {
    cfg.ledPin2[i] = prefs.getUChar(("ld2_" + String(i)).c_str(), 0);
    cfg.ledPol[i] = prefs.getUChar(("ldp_" + String(i)).c_str(), 0);
  }
  cfg.solarMode = prefs.getUChar("sol_mod", 0);
  cfg.solarLuxMult = prefs.getFloat("sol_lux", 200.0f);
  strlcpy(cfg.hwPresetId, prefs.getString("hw_pre", "").c_str(), sizeof(cfg.hwPresetId));
  for (int i = 0; i < 8; i++) {
    cfg.relayPins[i] = prefs.getUChar(("rl_p" + String(i)).c_str(), 0);
    strlcpy(cfg.relayNames[i], prefs.getString(("rl_n" + String(i)).c_str(), ("Реле " + String(i + 1)).c_str()).c_str(), SZ_16);
    cfg.relayModes[i] = prefs.getUChar(("rl_m" + String(i)).c_str(), 0);
    cfg.relayInv[i] = prefs.getBool(("rl_i" + String(i)).c_str(), false);
  }
  cfg.tftCropX = prefs.getUShort("tf_x", 0);
  cfg.tftCropY = prefs.getUShort("tf_y", 0);
  cfg.tftCropW = prefs.getUShort("tf_w", 0);
  cfg.tftCropH = prefs.getUShort("tf_h", 0);
  cfg.tftZoomPct = prefs.getUChar("tf_zm", 100);
  cfg.intOledSleepMode = prefs.getUChar("io_slp", 0);
  cfg.weatherZone = prefs.getUChar("w_zone", 0);
  cfg.i2sBclkPin = prefs.getUChar("i2s_b", 0);
  cfg.i2sLrcPin = prefs.getUChar("i2s_l", 0);
  cfg.i2sDinPin = prefs.getUChar("i2s_d", 0);
  cfg.audioVolPct = prefs.getUChar("au_vol", 75);
  cfg.volAlarmPct = prefs.getUChar("v_alm", 90);
  cfg.volSysPct = prefs.getUChar("v_sys", 70);
  cfg.volAiPct = prefs.getUChar("v_ai", 80);
  cfg.volMusicPct = prefs.getUChar("v_mus", 75);
  cfg.deepSleepEnabled = prefs.getBool("ds_en", false);
  cfg.deepSleepSec = prefs.getUShort("ds_sec", 300);
  cfg.sdCsPin = prefs.getUChar("sd_cs", 0);
  cfg.guestPortalEnabled = prefs.getBool("gp_en", false);
  strlcpy(cfg.adminKey, prefs.getString("adm_k", "1234").c_str(), sizeof(cfg.adminKey));
  cfg.adminRssiMin = prefs.getChar("adm_rs", -55);
  prefs.getBytes("car_bin", &cfg.car, sizeof(AutoConfig));
  bool hasNvsMarker = prefs.getBool("cfg_ok", false);
  prefs.end();
  auto isChipPinBad = [](uint8_t p) -> bool {
    if (p == 0 || p == 255) return false;
#if CONFIG_IDF_TARGET_ESP32S3
    return (p >= 26 && p <= 32) || (p > 48 && p < 100);
#elif CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32C6
    return (p >= 11 && p <= 17) || (p > 23 && p < 100);
#else
    return (p >= 6 && p <= 11) || (p > 39 && p < 100);
#endif
  };
  fs::FS* fs = getFlashFs();
  if (fs) {
    if (fs->exists("/config.bin")) fs->remove("/config.bin");
    if (!hasNvsMarker && fs->exists("/config.bak")) {
      File fb = fs->open("/config.bak", FILE_READ);
      while (fb && fb.available()) {
        String ln = fb.readStringUntil('\n'); ln.trim();
        int eq = ln.indexOf('='); if (eq <= 0) continue;
        String k = ln.substring(0, eq), v = ln.substring(eq + 1);
        if (k == "w_ssid") strlcpy(cfg.wifiSsid, v.c_str(), sizeof(cfg.wifiSsid));
        else if (k == "w_pass") strlcpy(cfg.wifiPass, v.c_str(), sizeof(cfg.wifiPass));
        else if (k == "ap_ssid") strlcpy(cfg.apSsid, v.c_str(), sizeof(cfg.apSsid));
        else if (k == "r24") cfg.radio24Mode = constrain(v.toInt(), 0, 2);
        else if (k == "io_en") cfg.internalOledEnabled = (v.toInt() != 0);
        else if (k == "io_sda") cfg.intOledSda = v.toInt();
        else if (k == "io_scl") cfg.intOledScl = v.toInt();
        else if (k == "io_rst") cfg.intOledRst = v.toInt();
        else if (k == "btn") cfg.btnPin = v.toInt();
        else if (k == "hw_pre") strlcpy(cfg.hwPresetId, v.c_str(), sizeof(cfg.hwPresetId));
        else if (k == "l_en") cfg.loraEnabled = (v.toInt() != 0);
        else if (k == "l_frq") cfg.loraFreq = v.toFloat();
        else if (k == "mq_en") cfg.mqttEnabled = (v.toInt() != 0);
        else if (k == "mq_srv") strlcpy(cfg.mqttServer, v.c_str(), sizeof(cfg.mqttServer));
        else if (k == "mq_top") strlcpy(cfg.mqttTopic, v.c_str(), sizeof(cfg.mqttTopic));
      }
      if (fb) fb.close();
    }
  }
  if (cfg.radio24Mode > 2) cfg.radio24Mode = 0;
  if (strlen(cfg.apSsid) == 0) strlcpy(cfg.apSsid, "Meshtastic-District", sizeof(cfg.apSsid));
  if (strlen(cfg.apPass) < 8) strlcpy(cfg.apPass, "12345678", sizeof(cfg.apPass));
  if (isChipPinBad(cfg.btnPin)) cfg.btnPin = 0;
  if (isChipPinBad(cfg.intOledSda) || isChipPinBad(cfg.intOledScl)) { cfg.intOledSda = 17; cfg.intOledScl = 18; cfg.intOledRst = 21; }
  if (cfg.intOledSda == 0 && cfg.sensorSdaPin > 0 && !isChipPinBad(cfg.sensorSdaPin)) { cfg.intOledSda = cfg.sensorSdaPin; cfg.intOledScl = cfg.sensorSclPin; }
  if (cfg.intOledRst == 0 && cfg.intOledSda == 17) cfg.intOledRst = 21;
  if (cfg.internalOledBrightness < 30) cfg.internalOledBrightness = 200;
  if (isChipPinBad(cfg.sensorSdaPin)) cfg.sensorSdaPin = 0;
  if (isChipPinBad(cfg.sensorSclPin)) cfg.sensorSclPin = 0;
  if (cfg.alarmHour > 23) cfg.alarmHour = 7;
  if (cfg.alarmMin > 59) cfg.alarmMin = 30;
  if (cfg.ipAutoPollMin == 0) cfg.ipAutoPollMin = 4;
  if (!hasNvsMarker) {
    cfg.cleanBootMode = true;
    cfg.cleanSelIdx = state.hasHwWifi ? 0 : 1;
    cfg.radio24Mode = state.hasHwWifi ? 0 : (state.hasHwBle ? 1 : 2);
    cfg.ledLoraPin = 0; cfg.intOledSda = 0; cfg.intOledScl = 0; cfg.intOledRst = 0;
    cfg.internalOledEnabled = false; cfg.loraEnabled = false; cfg.mqttEnabled = false; cfg.gpsEnabled = false;
    saveConfig();
  }
}

void saveConfig() {
  prefs.begin("mesh_ai_hub", false);
  prefs.putInt("gmt_off", cfg.gmtOffsetSec);
  prefs.putFloat("mag_dec", cfg.magDeclination);
  prefs.putUChar("lnc_pin", cfg.launcherBtnPin);
  prefs.putBool("lnc_scr", cfg.launcherScreenEnabled);
  prefs.putUChar("crd_src", cfg.coordSource);
  prefs.putDouble("fix_lat", cfg.fixedLat);
  prefs.putDouble("fix_lon", cfg.fixedLon);
  prefs.putFloat("fix_alt", cfg.fixedAlt);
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
  prefs.putBool("man_car2", cfg.manualCarousel);
  prefs.putBool("man_clk", cfg.manualClockMode);
  prefs.putUChar("man_cret", cfg.manualClockRetMin);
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
  prefs.putUChar("es_sda", cfg.extI2cSda);
  prefs.putUChar("es_scl", cfg.extI2cScl);
  for (int i = 0; i < 4; i++) {
    String p = "es" + String(i);
    prefs.putUChar((p + "m").c_str(), cfg.extSens[i].model);
    prefs.putString((p + "a").c_str(), cfg.extSens[i].alias);
    prefs.putUChar((p + "z").c_str(), cfg.extSens[i].zone);
    prefs.putBool((p + "s").c_str(), cfg.extSens[i].onScreen);
    prefs.putBool((p + "l").c_str(), cfg.extSens[i].toLora);
  }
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
  prefs.putUShort("l_tmin", cfg.loraTelMin);
  prefs.putBool("ip_apen", cfg.ipAutoPollEnabled);
  prefs.putUChar("ip_apmin", cfg.ipAutoPollMin);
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
  prefs.putUChar("ed_col", cfg.extDispColors);
  prefs.putUChar("mp_shp", cfg.mapCropShape);
  prefs.putUChar("mp_zm", cfg.mapSnapZoom);
  prefs.putUChar("prx_tp", cfg.proxyType);
  prefs.putString("prx_hst", cfg.proxyHost);
  prefs.putUShort("prx_prt", cfg.proxyPort);
  prefs.putString("prx_usr", cfg.proxyUser);
  prefs.putString("prx_pwd", cfg.proxyPass);
  prefs.putBool("sl_wifi", cfg.wifiSlideEnabled);
  prefs.putBool("sl_bat", cfg.batSlideEnabled);
  prefs.putBool("sl_ndlst", cfg.nodesListSlideEnabled);
  prefs.putBool("sl_linfo", cfg.loraInfoSlideEnabled);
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
  prefs.putBool("btn5_md", cfg.btn5Mode);
  prefs.putUChar("prg_ext", cfg.prgExtPin);
  prefs.putUChar("menu_btn", cfg.menuBtnPin);
  prefs.putUChar("up_btn", cfg.upBtnPin);
  prefs.putUChar("down_btn", cfg.downBtnPin);
  prefs.putBool("cln_bt", cfg.cleanBootMode);
  prefs.putUChar("cln_sel", cfg.cleanSelIdx);
  prefs.putUShort("car_sec", cfg.carouselSec);

  prefs.putBool("sc_face", cfg.faceScreenEnabled);
  prefs.putBool("sc_stat", cfg.statusScreenEnabled);
  prefs.putBool("sc_clk", cfg.clockScreenEnabled);
  prefs.putBool("sc_ntp", cfg.ntpScreenEnabled);
  prefs.putBool("sc_chat", cfg.chatScreenEnabled);
  prefs.putBool("sc_cal", cfg.calScreenEnabled);
  prefs.putBool("sc_aclk", cfg.analogClockScreenEnabled);
  prefs.putBool("ac_sec", cfg.analogSecHand);
  prefs.putUChar("ac_skin", cfg.analogSkin);
  prefs.putUChar("ac_shp", cfg.analogShape);
  prefs.putUChar("ac_bpos", cfg.analogBoxPos);
  prefs.putUChar("ac_top", cfg.analogTopFmt);
  prefs.putUChar("ac_bot", cfg.analogBotFmt);
  prefs.putUChar("ac_lft", cfg.analogLeftFmt);
  prefs.putUChar("ac_rgt", cfg.analogRightFmt);
  prefs.putBool("sc_nwet", cfg.netWeatherSlideEnabled);
  prefs.putBool("rad_mbg", cfg.radarMapBg);
  prefs.putUShort("dtn_days", cfg.dtnKeepDays);
  prefs.putBool("dtn_sync", cfg.dtnAutoSyncMeet);
  prefs.putBool("mq2_en", cfg.mqtt2Enabled);
  prefs.putBool("mq2_br", cfg.mqtt2BridgeLora);
  prefs.putString("mq2_srv", cfg.mqtt2Server);
  prefs.putUShort("mq2_prt", cfg.mqtt2Port);
  prefs.putString("mq2_usr", cfg.mqtt2User);
  prefs.putString("mq2_pas", cfg.mqtt2Pass);
  prefs.putString("mq2_top", cfg.mqtt2Topic);
  prefs.putUChar("mq3_md", cfg.mqtt3Mode);
  prefs.putBool("mq3_br", cfg.mqtt3BridgeLora);
  prefs.putBool("mq3_fo", cfg.mqtt3FailoverPrimary);
  prefs.putString("mq3_srv", cfg.mqtt3Server);
  prefs.putUShort("mq3_prt", cfg.mqtt3Port);
  prefs.putString("mq3_usr", cfg.mqtt3User);
  prefs.putString("mq3_pas", cfg.mqtt3Pass);
  prefs.putString("mq3_top", cfg.mqtt3Topic);
  prefs.putUChar("wn_md", cfg.wiredNetMode);
  prefs.putUChar("eth_cs", cfg.ethCsPin);
  prefs.putUChar("eth_int", cfg.ethIntPin);
  prefs.putUChar("eth_rst", cfg.ethRstPin);
  prefs.putUChar("usb_net", cfg.usbNetMode);
  prefs.putBool("l2_en", cfg.lora2Enabled);
  prefs.putBool("l2_txen", cfg.lora2TxEnabled);
  prefs.putBool("l2_ldo", cfg.lora2UseLdo);
  prefs.putBool("l_dbr", cfg.loraDualBridge);
  prefs.putUChar("l1_chip", cfg.lora1ChipType);
  prefs.putUChar("l2_chip", cfg.lora2ChipType);
  prefs.putUChar("l2_role", cfg.lora2Role);
  prefs.putUChar("l2_reb", cfg.lora2Rebroadcast);
  prefs.putUShort("l2_bcn", cfg.lora2BeaconSec);
  prefs.putUShort("l2_pos", cfg.lora2PosSec);
  prefs.putUShort("l2_tmin", cfg.lora2TelMin);
  prefs.putString("l2_cname", cfg.lora2ChanName);
  prefs.putString("l2_cpsk", cfg.lora2ChanPsk);
  prefs.putBool("l2_cupl", cfg.lora2ChanUplink);
  prefs.putBool("l2_cdwl", cfg.lora2ChanDownlink);
  prefs.putBool("l2_okmq", cfg.lora2OkToMqtt);
  prefs.putFloat("l2_frq", cfg.lora2Freq);
  prefs.putFloat("l2_foff", cfg.lora2FreqOffset);
  prefs.putUChar("l2_cnum", cfg.lora2ChanNum);
  prefs.putBool("l2_cmod", cfg.lora2CustomModem);
  prefs.putUChar("l2_pre", cfg.lora2ModemPreset);
  prefs.putFloat("l2_bw", cfg.lora2Bw);
  prefs.putUChar("l2_sf", cfg.lora2Sf);
  prefs.putUChar("l2_cr", cfg.lora2Cr);
  prefs.putChar("l2_pwr", cfg.lora2TxPower);
  prefs.putUChar("l2_tcxo", cfg.lora2Tcxo);
  prefs.putUChar("l2_rxb", cfg.lora2RxBoost);
  prefs.putUChar("l2_ldro", cfg.lora2Ldro);
  prefs.putUChar("l2_cs", cfg.lora2CsPin);
  prefs.putUChar("l2_dio1", cfg.lora2Dio1Pin);
  prefs.putUChar("l2_rst", cfg.lora2RstPin);
  prefs.putUChar("l2_busy", cfg.lora2BusyPin);
  prefs.putUChar("l2_sck", cfg.lora2SckPin);
  prefs.putUChar("l2_miso", cfg.lora2MisoPin);
  prefs.putUChar("l2_mosi", cfg.lora2MosiPin);
  prefs.putUChar("l2_fpwr", cfg.lora2FemPwrPin);
  prefs.putUChar("l2_fcsd", cfg.lora2FemCsdPin);
  prefs.putUChar("l2_frx", cfg.lora2FemRxPin);
  prefs.putUChar("l2_ftx", cfg.lora2FemTxPin);
  prefs.putBool("sc_mtx34", cfg.matrixStatusScreenEnabled);
  prefs.putBool("sc_map", cfg.mapScreenEnabled);
  prefs.putDouble("mp_lat", cfg.mapSnapLat);
  prefs.putDouble("mp_lon", cfg.mapSnapLon);
  prefs.putUShort("mp_sc", cfg.mapSnapScaleM);
  prefs.putBool("sc_rad", cfg.radarScreenEnabled);
  prefs.putUShort("rad_sc", cfg.radarScaleM);
  prefs.putUChar("rad_flt", cfg.radarFilter);
  prefs.putString("rad_tgt", cfg.radarTargetId);
  prefs.putUChar("cmp_mod", cfg.compassModel);
  prefs.putFloat("mag_dec", cfg.magDeclination);
  prefs.putShort("mag_off", cfg.magMountOffset);
  prefs.putBool("ebat_en", cfg.extBatEnabled);
  prefs.putUChar("ebat_p", cfg.extBatAdcPin);
  prefs.putFloat("ebat_m", cfg.extBatDivMult);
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
  prefs.putString("r_ids", cfg.relayLoraIds);
  prefs.putBool("inv_dsp", cfg.invertDisplay);
  prefs.putUChar("ui_lang", cfg.uiLang);
  prefs.putUChar("b_prof", cfg.batProfile);
  prefs.putFloat("b_vmin", cfg.batCustomMin);
  prefs.putFloat("b_vmax", cfg.batCustomMax);
  prefs.putUShort("mod_msk", cfg.enabledModulesMask);
  prefs.putBool("pca_en", cfg.pca9685Enabled);
  prefs.putBool("mcp_en", cfg.mcp23017Enabled);
  prefs.putUChar("ld_wf", cfg.ledWifiPin); prefs.putUChar("ld_bl", cfg.ledBlePin);
  prefs.putUChar("ld_usb", cfg.ledUsbPin); prefs.putUChar("ld_chg", cfg.ledChgPin);
  prefs.putUChar("ld_bat", cfg.ledBatPin); prefs.putUChar("ld_ai", cfg.ledAiPin);
  prefs.putUChar("ld_net", cfg.ledNetPin);
  prefs.putUChar("ld_ebat", cfg.ledExtBatPin); prefs.putUChar("ld_sol", cfg.ledSolarPin);
  for (int i = 0; i < 14; i++) {
    prefs.putUChar(("ld2_" + String(i)).c_str(), cfg.ledPin2[i]);
    prefs.putUChar(("ldp_" + String(i)).c_str(), cfg.ledPol[i]);
  }
  prefs.putUChar("sol_mod", cfg.solarMode); prefs.putFloat("sol_lux", cfg.solarLuxMult);
  prefs.putString("hw_pre", cfg.hwPresetId);
  for (int i = 0; i < 8; i++) {
    prefs.putUChar(("rl_p" + String(i)).c_str(), cfg.relayPins[i]);
    prefs.putString(("rl_n" + String(i)).c_str(), cfg.relayNames[i]);
    prefs.putUChar(("rl_m" + String(i)).c_str(), cfg.relayModes[i]);
    prefs.putBool(("rl_i" + String(i)).c_str(), cfg.relayInv[i]);
  }
  prefs.putUShort("tf_x", cfg.tftCropX); prefs.putUShort("tf_y", cfg.tftCropY);
  prefs.putUShort("tf_w", cfg.tftCropW); prefs.putUShort("tf_h", cfg.tftCropH);
  prefs.putUChar("tf_zm", cfg.tftZoomPct); prefs.putUChar("io_slp", cfg.intOledSleepMode);
  prefs.putUChar("w_zone", cfg.weatherZone); prefs.putUChar("i2s_b", cfg.i2sBclkPin);
  prefs.putUChar("i2s_l", cfg.i2sLrcPin); prefs.putUChar("i2s_d", cfg.i2sDinPin);
  prefs.putUChar("au_vol", cfg.audioVolPct);
  prefs.putUChar("v_alm", cfg.volAlarmPct); prefs.putUChar("v_sys", cfg.volSysPct);
  prefs.putUChar("v_ai", cfg.volAiPct); prefs.putUChar("v_mus", cfg.volMusicPct);
  prefs.putBool("ds_en", cfg.deepSleepEnabled);
  prefs.putUShort("ds_sec", cfg.deepSleepSec); prefs.putUChar("sd_cs", cfg.sdCsPin);
  prefs.putBool("gp_en", cfg.guestPortalEnabled); prefs.putString("adm_k", cfg.adminKey);
  prefs.putChar("adm_rs", cfg.adminRssiMin);
  prefs.putBytes("car_bin", &cfg.car, sizeof(AutoConfig));
  prefs.putBool("cfg_ok", true);
  prefs.end();
  fs::FS* fs = getFlashFs();
  if (fs) {
    File f = fs->open("/config.bak", FILE_WRITE);
    if (f) {
      f.println("w_ssid=" + String(cfg.wifiSsid));
      f.println("w_pass=" + String(cfg.wifiPass));
      f.println("ap_ssid=" + String(cfg.apSsid));
      f.println("r24=" + String(cfg.radio24Mode));
      f.println("io_en=" + String(cfg.internalOledEnabled ? 1 : 0));
      f.println("io_sda=" + String(cfg.intOledSda));
      f.println("io_scl=" + String(cfg.intOledScl));
      f.println("io_rst=" + String(cfg.intOledRst));
      f.println("btn=" + String(cfg.btnPin));
      f.println("hw_pre=" + String(cfg.hwPresetId));
      f.println("l_en=" + String(cfg.loraEnabled ? 1 : 0));
      f.println("l_frq=" + String(cfg.loraFreq, 3));
      f.println("mq_en=" + String(cfg.mqttEnabled ? 1 : 0));
      f.println("mq_srv=" + String(cfg.mqttServer));
      f.println("mq_top=" + String(cfg.mqttTopic));
      f.close();
    }
  }
}

String nvsNodeKey(const char* pref, const String &id) {
  if (id.length() <= 11) return String(pref) + id;
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < id.length(); i++) { h ^= (uint8_t)id[i]; h *= 16777619UL; }
  char b[16]; snprintf(b, sizeof(b), "%s%08x", pref, h);
  return String(b);
}

String utf8Trunc4(const String &s) {
  size_t i = 0, chars = 0;
  while (i < s.length() && chars < 4) {
    uint8_t c = (uint8_t)s[i];
    size_t step = (c < 0x80) ? 1 : ((c & 0xE0) == 0xC0 ? 2 : ((c & 0xF0) == 0xE0 ? 3 : 4));
    if (i + step > s.length()) break;
    i += step; chars++;
  }
  return s.substring(0, i);
}

#endif
