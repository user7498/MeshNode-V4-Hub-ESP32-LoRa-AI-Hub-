#ifndef CONFIG_H
#define CONFIG_H
#include <Arduino.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <FFat.h>
#include <esp_chip_info.h>
#include <esp_partition.h>

static bool isFfatActive = false;

inline fs::FS* getFlashFs() {
  static fs::FS* activeFs = nullptr;
  if (activeFs) return activeFs;
  if (esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs") != nullptr) {
    if (LittleFS.begin(true)) { activeFs = &LittleFS; isFfatActive = false; return activeFs; }
  }
  if (esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_FAT, "ffat") != nullptr) {
    if (FFat.begin(true)) { activeFs = &FFat; isFfatActive = true; return activeFs; }
  }
  if (LittleFS.begin(true)) { activeFs = &LittleFS; isFfatActive = false; return activeFs; }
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
  bool useProxy = false;
  bool ok = false;
};

struct ExtraRadioSlot {
  uint8_t chipType = 0; // 0=Нет (Выкл), 1=SX1262, 2=E22-400M/900M, 3=SX1278/76, 4=SX1280 (2.4G), 5=Внешн.Wi-Fi (SPI/UART), 6=Радио-ресивер (433/868/FM), 7=Спутник/ИК/УЗ модем
  bool txEnabled = true;
  bool useLdo = false;
  bool bridgeAll = true;
  float freq = 869.075f;
  float freqOffset = 0.0f;
  uint8_t chanNum = 0;
  uint8_t modemPreset = 0;
  bool customModem = false;
  float bw = 250.0f;
  uint8_t sf = 11;
  uint8_t cr = 5;
  int8_t txPower = 20;
  uint8_t tcxo = 1;
  uint8_t rxBoost = 2;
  uint8_t ldro = 1;
  uint8_t role = 0;
  uint8_t rebroadcast = 0;
  uint16_t beaconSec = 3600;
  uint16_t posSec = 3600;
  uint16_t telMin = 0;
  char chanName[SZ_32] = "LongFast";
  char chanPsk[SZ_64] = "AQ==";
  bool chanUplink = true;
  bool chanDownlink = true;
  bool okToMqtt = true;
  uint8_t csPin = 0, dio1Pin = 0, rstPin = 0, busyPin = 0;
  uint8_t sckPin = 0, misoPin = 0, mosiPin = 0;
  uint8_t femPwrPin = 0, femCsdPin = 0, femRxPin = 0, femTxPin = 0;
};

struct BusPeripheralSlot {
  uint8_t devType = 0; // 0=Выкл, 1=GPRS/2G/3G/4G модем, 2=Оптоволокно, 3=MAX232 (RS-232), 4=MAX485 (RS-485), 5=Ethernet W5500, 6=Радио/Аудио-ресивер, 7=Спутник/ИК/УЗ модем, 8=Расширитель SC16IS752 (2xUART), 9=Мультиплексор TCA9548A (8xI2C)
  uint8_t busType = 0; // 0=UART-1, 1=UART-2, 2=I2C-0, 3=I2C-1, 4=SPI-1, 5=SPI-2, 6=I2S, 7=Расшир.UART/I2C
  uint8_t pin1 = 0, pin2 = 0, pin3 = 0, pin4 = 0;
  uint32_t baudOrAddr = 115200;
  bool enabled = false;
  char label[SZ_16] = "";
};

struct UsbHubPortSlot {
  uint8_t devType = 0; // 0=Выкл/Пусто, 1=Флешка/SSD/HDD(ТОЛЬКО С ВНЕШНИМ ПИТАНИЕМ!), 2=Принтер (ESC-POS/PCL), 3=Камера/Регистратор (UVC), 4=4G/3G/2G Модем / Смартфон, 5=USB-UART мост, 6=Клавиатура/Сканер HID
  bool enabled = false;
  char label[SZ_16] = "";
};

struct MqttBrokerSlot {
  bool enabled = false;
  bool bridgeLora = true;
  bool useProxy = false;
  bool encEnabled = true;    // Encryption Enabled (Шифрование пакета)
  bool jsonEnabled = false;  // JSON Enabled (2/json/... формат для ONEmesh)
  bool tlsEnabled = false;   // TLS / SSL (порт 8883)
  bool proxyClient = true;   // Proxy to Client (проксирование чужих нод LoRa <-> MQTT)
  uint8_t mode = 1;          // 1=Клиент, 2=Встроенный мини-брокер TCP:1883
  bool failover = false;
  uint8_t chanMask = 0x3F;
  char server[SZ_64] = "";
  uint16_t port = 1883;
  char user[SZ_32] = "meshdev";
  char pass[SZ_32] = "large4cats";
  char topic[SZ_64] = "msh/RU/#";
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
  uint16_t proxyRouteMask;        // Бит 0..5: MQTT #1..#6, Бит 6: Погода, Бит 7: Карты/Геокодинг
  ExtraRadioSlot radioEx[4];      // Доп. радиомодули #3, #4, #5, #6 (вместе с #1 и #2 = 6 равноправных модулей)
  MqttBrokerSlot mqttCh[6];       // 6 равноправных брокеров MQTT
  BusPeripheralSlot busSlot[10];  // 10 универсальных слотов по шинам (UART/I2C/SPI/I2S/Расширители)
  UsbHubPortSlot usbHub[8];       // 8 портов USB-OTG хаба (Флешка/HDD, Принтер, Камера, Модем)
  bool pwrLogEnabled;             // Вести журнал питания (/logs/power_log.csv)
  uint8_t pwrLogDays;             // Срок хранения журнала питания (1..200 суток)
  uint8_t pwrLogMin;              // Период записи телеметрии питания в лог (0=выкл, 15..120 мин)
  int16_t mqttMaxDistKm;          // Фильтр MQTT: -1=только по хопам LoRa, 0=без ограничений, >0=макс. км от базы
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
  bool mqttExtraConn[6] = {false, false, false, false, false, false};
  bool radioExReady[4] = {false, false, false, false};
  String radioExDebug[4] = {"OFF", "OFF", "OFF", "OFF"};
  String usbOtgDevInfo = "USB-Хаб: ожидание";
  String lastRebootReason = "Старт";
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
    if (!fs->exists("/logs")) fs->mkdir("/logs");
    if (fs->exists("/logs/error.log")) {
      File chk = fs->open("/logs/error.log", FILE_READ);
      size_t sz = chk ? chk.size() : 0;
      if (chk) chk.close();
      if (sz > 16384) {
        if (fs->exists("/logs/error.old")) fs->remove("/logs/error.old");
        fs->rename("/logs/error.log", "/logs/error.old");
      }
    }
    File ef = fs->open("/logs/error.log", FILE_APPEND);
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
  strlcpy(cfg.apSsid, "Meshtastic-District", sizeof(cfg.apSsid));
  strlcpy(cfg.apPass, "12345678", sizeof(cfg.apPass));
  strlcpy(cfg.ntpPool, "ru.pool.ntp.org, ntp.ix.ru, pool.ntp.org", sizeof(cfg.ntpPool));
  cfg.gmtOffsetSec = 18000;
  cfg.ntpServerEnabled = true;
  cfg.wifiTxPower = 1;
  cfg.manualClockMode = true;
  cfg.manualClockRetMin = 2;
  cfg.mascotEmotion = 0;
  strlcpy(cfg.mascotPhrase, "", sizeof(cfg.mascotPhrase));
  cfg.pwrLogEnabled = true;
  cfg.pwrLogDays = 30;
  cfg.mqttMaxDistKm = -1;
  strlcpy(cfg.alarmText, "Бодрого утра!", sizeof(cfg.alarmText));
  cfg.aiGatewayEnabled = true;
  strlcpy(cfg.pcHostIp, "192.168.1.100", sizeof(cfg.pcHostIp));
  strlcpy(cfg.aiName, "Джарвис", sizeof(cfg.aiName));
  cfg.koboldPort = 5001; cfg.bridgePort = 5050; cfg.forwardLoraToVoice = true;
  strlcpy(cfg.relay1Name, "Свет", sizeof(cfg.relay1Name));
  strlcpy(cfg.relay2Name, "Реле 2", sizeof(cfg.relay2Name));
  cfg.gpsBaud = 9600; cfg.coordSource = 2;
  cfg.fixedLat = 55.1711; cfg.fixedLon = 59.6508; cfg.fixedAlt = 400.0;
  cfg.tankEmptyCm = 100;
  cfg.loraTxEnabled = true; cfg.loraFreq = 869.075f; cfg.loraBw = 250.0f; cfg.loraSf = 11; cfg.loraCr = 5;
  cfg.loraHopLimit = 3; cfg.loraBeaconSec = 3600; cfg.loraPosSec = 3600;
  cfg.ipAutoPollEnabled = true; cfg.ipAutoPollMin = 4;
  cfg.loraOkToMqtt = true; cfg.loraChanUplink = true; cfg.loraChanDownlink = true;
  cfg.loraTxPower = 20; cfg.loraTcxo = 1; cfg.loraRxBoost = 2; cfg.loraLdro = 1;
  strlcpy(cfg.nodeShortName, "684c", sizeof(cfg.nodeShortName));
  strlcpy(cfg.nodeLongName, "Meshtastic 684c", sizeof(cfg.nodeLongName));
  strlcpy(cfg.loraChanName, "LongFast", sizeof(cfg.loraChanName));
  strlcpy(cfg.loraChanPsk, "AQ==", sizeof(cfg.loraChanPsk));
  cfg.loraAllowLegacyDm = true;
  strlcpy(cfg.mqttServer, "mqtt.meshtastic.org", sizeof(cfg.mqttServer));
  cfg.mqttPort = 1883;
  strlcpy(cfg.mqttUser, "meshdev", sizeof(cfg.mqttUser));
  strlcpy(cfg.mqttPass, "large4cats", sizeof(cfg.mqttPass));
  strlcpy(cfg.mqttTopic, "msh/RU/#", sizeof(cfg.mqttTopic));
  cfg.mqttBridgeLora = true;
  cfg.internalOledBrightness = 200; cfg.extDispBrightness = 220;
  cfg.extDispW = 128; cfg.extDispH = 64; cfg.extDispColors = 3;
  cfg.proxyPort = 1080; cfg.proxyRouteMask = 0;
  cfg.wifiSlideEnabled = true; cfg.batSlideEnabled = true; cfg.nodesListSlideEnabled = true; cfg.loraInfoSlideEnabled = true;
  cfg.faceScreenEnabled = true; cfg.statusScreenEnabled = true; cfg.clockScreenEnabled = true; cfg.ntpScreenEnabled = true;
  cfg.chatScreenEnabled = true; cfg.calScreenEnabled = true; cfg.analogClockScreenEnabled = true; cfg.analogSecHand = true;
  cfg.analogBoxPos = 1; cfg.analogLeftFmt = 2; cfg.analogRightFmt = 3;
  cfg.matrixStatusScreenEnabled = true; cfg.netWeatherSlideEnabled = true;
  cfg.mapSnapScaleM = 200; cfg.radarScaleM = 1000;
  cfg.dtnKeepDays = 90; cfg.dtnAutoSyncMeet = true;
  strlcpy(cfg.mqtt2Server, "mqtt.meshtastic.org", sizeof(cfg.mqtt2Server)); cfg.mqtt2Port = 1883;
  strlcpy(cfg.mqtt2User, "meshdev", sizeof(cfg.mqtt2User)); strlcpy(cfg.mqtt2Pass, "large4cats", sizeof(cfg.mqtt2Pass));
  strlcpy(cfg.mqtt2Topic, "msh/RU/#", sizeof(cfg.mqtt2Topic)); cfg.mqtt2BridgeLora = true;
  cfg.mqtt3Port = 1883; strlcpy(cfg.mqtt3User, "meshdev", sizeof(cfg.mqtt3User)); strlcpy(cfg.mqtt3Pass, "large4cats", sizeof(cfg.mqtt3Pass));
  strlcpy(cfg.mqtt3Topic, "msh/RU/#", sizeof(cfg.mqtt3Topic)); cfg.mqtt3BridgeLora = true; cfg.mqtt3FailoverPrimary = true;
  cfg.lora1ChipType = 1; cfg.lora2Freq = 433.075f; cfg.lora2Bw = 250.0f; cfg.lora2Sf = 11; cfg.lora2Cr = 5;
  cfg.lora2TxPower = 20; cfg.lora2Tcxo = 1; cfg.lora2RxBoost = 2; cfg.lora2Ldro = 1;
  cfg.lora2BeaconSec = 3600; cfg.lora2PosSec = 3600;
  strlcpy(cfg.lora2ChanName, "LongFast", sizeof(cfg.lora2ChanName)); strlcpy(cfg.lora2ChanPsk, "AQ==", sizeof(cfg.lora2ChanPsk));
  cfg.lora2ChanUplink = true; cfg.lora2ChanDownlink = true; cfg.lora2OkToMqtt = true; cfg.loraDualBridge = true;
  cfg.batDivMult = 4.9f; cfg.solarMaxV = 6.0f; cfg.extBatDivMult = 5.7f; cfg.solarLuxMult = 200.0f;
  cfg.ledNormPct = 60; cfg.ledErrPct = 88; cfg.nightDimPct = 35;
  cfg.tftZoomPct = 100; cfg.audioVolPct = 75; cfg.volAlarmPct = 90; cfg.volSysPct = 70; cfg.volAiPct = 80; cfg.volMusicPct = 75;
  cfg.deepSleepSec = 300; strlcpy(cfg.adminKey, "1234", sizeof(cfg.adminKey)); cfg.adminRssiMin = -55;
#if CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32C6 || CONFIG_IDF_TARGET_ESP32H2
  cfg.btnPin = 9;
#else
  cfg.btnPin = 0;
#endif
  fs::FS* fs = getFlashFs();
  bool hasJson = (fs && fs->exists("/config/06_assistant_net.json"));
  if (!hasJson) {
    cfg.cleanBootMode = true;
    cfg.cleanSelIdx = state.hasHwWifi ? 0 : 1;
    cfg.radio24Mode = state.hasHwWifi ? 0 : (state.hasHwBle ? 1 : 2);
  }
}

void saveConfig() {
  // Настройки хранятся строго в /config/06_assistant_net.json; NVS используется только для времени (last_utc / last_ep)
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
