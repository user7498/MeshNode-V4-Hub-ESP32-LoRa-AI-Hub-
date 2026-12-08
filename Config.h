#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <Preferences.h>
#include <vector>

// ================= НАСТРОЙКИ WI-FI ПО УМОЛЧАНИЮ =================
// Впишите сюда имя и пароль вашего домашнего роутера перед прошивкой
   #define DEFAULT_WIFI_SSID "Имя_вашего_WiFi"
   #define DEFAULT_WIFI_PASS "Пароль_от_WiFi"

// Структура для обнаруженных по LoRa соседних узлов
struct LoraNodeData {
  String id;              // ID узла (!a1b2c3d4)
  String shortName;       // Короткое имя (4 символа, например, BALK)
  float temp;             // Всегда хранится в °C
  float hum;              // %
  float press;            // Всегда хранится в мм рт. ст.
  int rssi;
  float snr;
  unsigned long lastSeen;
  bool selectedForScreen; // Выбран ли для показа в карусели метео
};

// Сообщение для экрана чата (из LoRa или от ИИ с ПК)
struct ChatMessage {
  String sender;          // Кто прислал (например, BALK или AI)
  String text;            // Текст сообщения
  String timeStr;         // Время получения
  bool isIncomingLora;    // true = пришло по радиоканалу (надо передать на ПК для озвучки)
};

// Главная структура настроек (сохраняется во флеш-память)
struct SystemConfig {
  // 1. Сеть Wi-Fi, NTP и Единицы измерения
  char wifiSsid[32];
  char wifiPass[64];
  char apSsid[32];
  char apPass[32];
  char ntpPool[64];
  int gmtOffsetSec;         // Часовой пояс в сек (по умолчанию +5 = 18000)
  bool imperialUnits;       // false = Метрическая (°C, мм рт.ст., м), true = Имперская (°F, inHg, ft)

  // 2. Ассистент (Лицо, Эмоции, Фраза, Будильник, Таймер)
  uint8_t mascotEmotion;    // 0=Авто/По времени суток, 1=Радость(^ ^), 2=Спокойный(- -), 3=Удивление(O O), 4=Хитрый(> <), 5=Сон(u u)
  char mascotPhrase[128];   // Подпись/фраза под глазами на экране Лица
  uint8_t buzzerPin;        // Пин зуммера/вибро для будильника и таймера (0 = отключено)
  bool alarmEnabled;        // Будильник Вкл/Выкл
  uint8_t alarmHour;        // Час будильника (0..23)
  uint8_t alarmMin;         // Минута будильника (0..59)
  char alarmText[128];      // Фраза при срабатывании будильника

  // 3. Шлюз ИИ на ПК (KoboldCpp / Голос) и Умный дом
  bool aiGatewayEnabled;    // Связь с ПК (Джарвис / KoboldCpp)
  char pcHostIp[32];        // IP адрес компьютера в локальной сети
  uint16_t koboldPort;      // Порт KoboldCpp (дефолт 5001)
  uint16_t bridgePort;      // Порт локального скрипта-моста голоса/ПК (дефолт 5050)
  bool forwardLoraToVoice;  // Пересылать входящие сообщения LoRa на ПК для озвучки

  // Умный дом (управляемые выходы / реле на плате)
  uint8_t relay1Pin;        // Пин реле 1 (0 = отключено)
  char relay1Name[32];      // Имя нагрузки 1 (например, Свет)
  uint8_t relay2Pin;        // Пин реле 2 (0 = отключено)
  char relay2Name[32];      // Имя нагрузки 2 (например, Реле 2)

  // 4. Модуль GPS и координаты
  bool gpsEnabled;          // Движок Вкл/Выкл GPS
  uint8_t gpsPwrPin;        // Пин питания GNSS (0 = питание выкл и опрос не идёт). V4: 34
  uint8_t gpsRxPin;         // V4: 42
  uint8_t gpsTxPin;         // V4: 41
  uint32_t gpsBaud;         // Дефолт 9600
  uint8_t coordSource;      // 0 = GPS, 1 = Телефон (браузер), 2 = Фиксированные вручную
  double fixedLat;
  double fixedLon;
  float fixedAlt;

  // 5. Локальные метеодатчики (I2C)
  uint8_t baroSensorType;   // 0 = Отключен, 1 = BME280 (T+H+P), 2 = BMP280 (T+P)
  uint8_t humSensorType;    // 0 = Отключен, 1 = AHT10 (T+H), 2 = AHT20 (T+H)
  float tempOffset;         // Калибровка температуры в °C (например, -1.5)
  uint8_t sensorSdaPin;     // V4: 17
  uint8_t sensorSclPin;     // V4: 18

  // 6. LoRa (SX1262) — нейтральная аббревиатура без привязки к имени ИИ
  bool loraEnabled;
  float loraFreq;           // Дефолт 868.075 МГц
  uint8_t loraModemPreset;  // 0=LongFast, 1=LongSlow, 2=LongModerate, 3=MediumFast, 4=ShortFast
  uint8_t loraRole;         // 0=CLIENT, 1=CLIENT_MUTE, 2=ROUTER, 3=TRACKER
  char nodeShortName[8];    // Анонимная аббревиатура в эфире (дефолт N742)
  uint8_t loraCsPin;        // V4: 8
  uint8_t loraDio1Pin;      // V4: 14
  uint8_t loraRstPin;       // V4: 12
  uint8_t loraBusyPin;      // V4: 13
  uint8_t loraSckPin;       // V4: 9
  uint8_t loraMisoPin;      // V4: 11
  uint8_t loraMosiPin;      // V4: 10

  // 7. Встроенный OLED (внутри корпуса) и Кнопка управления
  bool internalOledEnabled;
  bool internalOledMirror;  // true = дублировать внешний экран, false = сводка статуса
  uint8_t intOledBrightness;// Яркость/контраст встроенного OLED (0..255)
  uint8_t intOledSda;       // V4: 17
  uint8_t intOledScl;       // V4: 18
  uint8_t intOledRst;       // V4: 21
  uint8_t btnPin;           // Кнопка переключения слайдов (0 = штатная PRG на Heltec V4, 255 = выкл)

  // 8. Универсальный внешний дисплей / Видео-мост
  uint8_t extDispBus;       // 0 = Выкл, 1 = I2C, 2 = SPI, 3 = UART-Bridge (JSON для 3.5"-7" / 50" ТВ)
  uint8_t extDispChip;      // 0 = SSD1306, 1 = SH1106, 2 = ST7789, 3 = ST7735, 4 = Другой/Bridge
  uint8_t extDispBrightness;// Яркость внешнего экрана (0..255, PWM на BL или контраст I2C)
  uint16_t extDispW;        // Ширина (128, 240, 320...)
  uint16_t extDispH;        // Высота (64, 160, 240, 320...)
  uint8_t extDispSdaMosi;   // SDA / MOSI / TX
  uint8_t extDispSclSclk;   // SCL / SCLK / RX
  uint8_t extDispCs;        // CS
  uint8_t extDispDc;        // DC
  uint8_t extDispRst;       // RST
  uint8_t extDispBl;        // Подсветка BL (255 = нет)

  // 9. Настройки карусели и включённых слайдов
  uint16_t carouselSec;     // Время показа слайда в сек (0 = рандом от 3 до 15 сек!)
  bool faceScreenEnabled;   // Слайд 1: Лицо маскота + фраза (без часов!)
  bool bigClockScreenEnabled;// Слайд 2: Крупные часы на весь экран + мелкая дата
  bool ntpScreenEnabled;    // Слайд 3: NTP-часы (GPS / NET + рандомные глаза между ними)
  bool chatScreenEnabled;   // Слайд ЧАТА в карусели дисплея
  char savedLoraIds[128];   // Список выбранных ID узлов через запятую
};

// Текущее состояние системы в реальном времени (внутри всегда метрическое)
struct SystemState {
  // Время и GPS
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

  // Будильник и Таймер (runtime)
  bool alarmRinging = false;
  int lastAlarmTriggerMin = -1;
  bool timerRunning = false;
  uint32_t timerRemainingSec = 0;
  bool timerRinging = false;

  // Телеметрия локальная (Дом)
  float homeTemp = NAN;
  float homeHum = NAN;
  float homePress = NAN;

  // Телеметрия из интернета (Улица)
  float netTemp = NAN;
  float netHum = NAN;
  float netPress = NAN;
  bool weatherOk = false;

  // Умный дом, голос Джарвиса и управление экраном
  bool relay1State = false;
  bool relay2State = false;
  bool pcOnline = false;
  bool voiceListening = false;    // true = активен голосовой режим Джарвиса ("О_о")
  unsigned long voiceActiveUntil = 0;
  bool nextSlideRequested = false;// Триггер от физической кнопки PRG
  bool brightnessDirty = false;   // Триггер обновления яркости на лету
  String ntpEyeStr = "^ ^";       // Мини-глаза для NTP экрана (меняются каждую секунду)
  String facePhraseRuntime = "";  // Временная фраза от ИИ (если пусто — берётся cfg.mascotPhrase)

  // Сеть, LoRa и Чат
  String ipAddress = "0.0.0.0";
  uint32_t loraRxCount = 0;
  uint32_t loraTxCount = 0;
  std::vector<LoraNodeData> loraNodes;
  std::vector<ChatMessage> chatHistory;
  bool newChatAlert = false;
};

extern SystemConfig cfg;
extern SystemState state;
extern Preferences prefs;

// ================= КОНВЕРТАЦИЯ МЕТРИЧЕСКАЯ / ИМПЕРСКАЯ =================

inline float convTemp(float tempC) {
  if (isnan(tempC)) return NAN;
  return cfg.imperialUnits ? (tempC * 1.8f + 32.0f) : tempC;
}

inline const char* unitTemp() {
  return cfg.imperialUnits ? "F" : "C";
}

inline float convPress(float pressMmHg) {
  if (isnan(pressMmHg)) return NAN;
  return cfg.imperialUnits ? (pressMmHg * 0.0393701f) : pressMmHg;
}

inline const char* unitPress() {
  return cfg.imperialUnits ? "inHg" : "mmHg";
}

inline float convDist(float meters) {
  if (isnan(meters)) return NAN;
  return cfg.imperialUnits ? (meters * 3.28084f) : meters;
}

inline const char* unitDist() {
  return cfg.imperialUnits ? "ft" : "m";
}

inline String fmtTemp(float tempC) {
  if (isnan(tempC)) return "--.-";
  char buf[20];
  // Символ градуса ° (UTF-8 \xC2\xB0)
  snprintf(buf, sizeof(buf), "%.1f\xC2\xB0%s", convTemp(tempC), unitTemp());
  return String(buf);
}

inline String fmtPress(float pressMmHg) {
  if (isnan(pressMmHg)) return "---";
  char buf[20];
  if (cfg.imperialUnits) {
    snprintf(buf, sizeof(buf), "%.2f inHg", convPress(pressMmHg));
  } else {
    snprintf(buf, sizeof(buf), "%.0f mm", pressMmHg);
  }
  return String(buf);
}

inline String fmtDist(float meters) {
  if (isnan(meters)) return "--";
  char buf[16];
  snprintf(buf, sizeof(buf), "%.1f%s", convDist(meters), unitDist());
  return String(buf);
}

// ================= СОХРАНЕНИЕ И ЗАГРУЗКА НАСТРОЕК =================

void loadConfig() {
  prefs.begin("mesh_ai_hub", true);
  strlcpy(cfg.wifiSsid, prefs.getString("w_ssid", DEFAULT_WIFI_SSID).c_str(), sizeof(cfg.wifiSsid));
  strlcpy(cfg.wifiPass, prefs.getString("w_pass", DEFAULT_WIFI_PASS).c_str(), sizeof(cfg.wifiPass));
  strlcpy(cfg.apSsid, prefs.getString("ap_ssid", "MeshNode-V4").c_str(), sizeof(cfg.apSsid));
  strlcpy(cfg.apPass, prefs.getString("ap_pass", "12345678").c_str(), sizeof(cfg.apPass));
  strlcpy(cfg.ntpPool, prefs.getString("ntp_pool", "ru.pool.ntp.org").c_str(), sizeof(cfg.ntpPool));
  cfg.gmtOffsetSec  = prefs.getInt("gmt_off", 18000);
  cfg.imperialUnits = prefs.getBool("imp_u", false);

  cfg.mascotEmotion = prefs.getUChar("m_emo", 0);
  strlcpy(cfg.mascotPhrase, prefs.getString("m_phr", "Система в норме").c_str(), sizeof(cfg.mascotPhrase));
  cfg.buzzerPin     = prefs.getUChar("buz_pin", 0);
  cfg.alarmEnabled  = prefs.getBool("al_en", false);
  cfg.alarmHour     = prefs.getUChar("al_h", 7);
  cfg.alarmMin      = prefs.getUChar("al_m", 30);
  strlcpy(cfg.alarmText, prefs.getString("al_txt", "Доброе утро! Пора вставать").c_str(), sizeof(cfg.alarmText));

  cfg.aiGatewayEnabled   = prefs.getBool("ai_en", true);
  strlcpy(cfg.pcHostIp, prefs.getString("pc_ip", "192.168.1.100").c_str(), sizeof(cfg.pcHostIp));
  cfg.koboldPort         = prefs.getUShort("kb_port", 5001);
  cfg.bridgePort         = prefs.getUShort("br_port", 5050);
  cfg.forwardLoraToVoice = prefs.getBool("fw_voice", true);

  cfg.relay1Pin = prefs.getUChar("r1_pin", 0);
  strlcpy(cfg.relay1Name, prefs.getString("r1_name", "Свет").c_str(), sizeof(cfg.relay1Name));
  cfg.relay2Pin = prefs.getUChar("r2_pin", 0);
  strlcpy(cfg.relay2Name, prefs.getString("r2_name", "Реле 2").c_str(), sizeof(cfg.relay2Name));

  cfg.gpsEnabled  = prefs.getBool("gps_en", true);
  cfg.gpsPwrPin   = prefs.getUChar("gps_pwr", 34);
  cfg.gpsRxPin    = prefs.getUChar("gps_rx", 42);
  cfg.gpsTxPin    = prefs.getUChar("gps_tx", 41);
  cfg.gpsBaud     = prefs.getUInt("gps_baud", 9600);
  cfg.coordSource = prefs.getUChar("c_src", 0);
  cfg.fixedLat    = prefs.getDouble("f_lat", 55.1711);
  cfg.fixedLon    = prefs.getDouble("f_lon", 59.6508);
  cfg.fixedAlt    = prefs.getFloat("f_alt", 400.0);

  cfg.baroSensorType = prefs.getUChar("baro_t", 1); // 1 = BME280
  cfg.humSensorType  = prefs.getUChar("hum_t", 1);  // 1 = AHT10
  cfg.tempOffset     = prefs.getFloat("t_off", 0.0f);
  cfg.sensorSdaPin   = prefs.getUChar("s_sda", 17);
  cfg.sensorSclPin   = prefs.getUChar("s_scl", 18);

  cfg.loraEnabled     = prefs.getBool("lora_en", true);
  cfg.loraFreq        = prefs.getFloat("lora_frq", 868.075);
  cfg.loraModemPreset = prefs.getUChar("l_preset", 0); // 0 = LongFast
  cfg.loraRole        = prefs.getUChar("l_role", 0);   // 0 = CLIENT
  strlcpy(cfg.nodeShortName, prefs.getString("n_name", "N742").c_str(), sizeof(cfg.nodeShortName));
  cfg.loraCsPin   = prefs.getUChar("l_cs", 8);
  cfg.loraDio1Pin = prefs.getUChar("l_dio1", 14);
  cfg.loraRstPin  = prefs.getUChar("l_rst", 12);
  cfg.loraBusyPin = prefs.getUChar("l_busy", 13);
  cfg.loraSckPin  = prefs.getUChar("l_sck", 9);
  cfg.loraMisoPin = prefs.getUChar("l_miso", 11);
  cfg.loraMosiPin = prefs.getUChar("l_mosi", 10);

  cfg.internalOledEnabled = prefs.getBool("io_en", true);
  cfg.internalOledMirror  = prefs.getBool("io_mir", false);
  cfg.intOledBrightness   = prefs.getUChar("io_br", 200);
  cfg.intOledSda = prefs.getUChar("io_sda", 17);
  cfg.intOledScl = prefs.getUChar("io_scl", 18);
  cfg.intOledRst = prefs.getUChar("io_rst", 21);
  cfg.btnPin     = prefs.getUChar("btn_pin", 0); // GPIO 0 (PRG)

  cfg.extDispBus        = prefs.getUChar("ed_bus", 0);
  cfg.extDispChip       = prefs.getUChar("ed_chip", 2);
  cfg.extDispBrightness = prefs.getUChar("ed_br", 220);
  cfg.extDispW          = prefs.getUShort("ed_w", 240);
  cfg.extDispH          = prefs.getUShort("ed_h", 240);
  cfg.extDispSdaMosi    = prefs.getUChar("ed_mosi", 45);
  cfg.extDispSclSclk    = prefs.getUChar("ed_sclk", 47);
  cfg.extDispCs         = prefs.getUChar("ed_cs", 48);
  cfg.extDispDc         = prefs.getUChar("ed_dc", 15);
  cfg.extDispRst        = prefs.getUChar("ed_rst", 16);
  cfg.extDispBl         = prefs.getUChar("ed_bl", 6);

  cfg.carouselSec           = prefs.getUShort("car_sec", 0);
  cfg.faceScreenEnabled     = prefs.getBool("sc_face", true);
  cfg.bigClockScreenEnabled = prefs.getBool("sc_bclk", true);
  cfg.ntpScreenEnabled      = prefs.getBool("sc_ntp", true);
  cfg.chatScreenEnabled     = prefs.getBool("sc_chat", true);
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

  prefs.putUChar("baro_t", cfg.baroSensorType);
  prefs.putUChar("hum_t", cfg.humSensorType);
  prefs.putFloat("t_off", cfg.tempOffset);
  prefs.putUChar("s_sda", cfg.sensorSdaPin);
  prefs.putUChar("s_scl", cfg.sensorSclPin);

  prefs.putBool("lora_en", cfg.loraEnabled);
  prefs.putFloat("lora_frq", cfg.loraFreq);
  prefs.putUChar("l_preset", cfg.loraModemPreset);
  prefs.putUChar("l_role", cfg.loraRole);
  prefs.putString("n_name", cfg.nodeShortName);
  prefs.putUChar("l_cs", cfg.loraCsPin);
  prefs.putUChar("l_dio1", cfg.loraDio1Pin);
  prefs.putUChar("l_rst", cfg.loraRstPin);
  prefs.putUChar("l_busy", cfg.loraBusyPin);
  prefs.putUChar("l_sck", cfg.loraSckPin);
  prefs.putUChar("l_miso", cfg.loraMisoPin);
  prefs.putUChar("l_mosi", cfg.loraMosiPin);

  prefs.putBool("io_en", cfg.internalOledEnabled);
  prefs.putBool("io_mir", cfg.internalOledMirror);
  prefs.putUChar("io_br", cfg.intOledBrightness);
  prefs.putUChar("io_sda", cfg.intOledSda);
  prefs.putUChar("io_scl", cfg.intOledScl);
  prefs.putUChar("io_rst", cfg.intOledRst);
  prefs.putUChar("btn_pin", cfg.btnPin);

  prefs.putUChar("ed_bus", cfg.extDispBus);
  prefs.putUChar("ed_chip", cfg.extDispChip);
  prefs.putUChar("ed_br", cfg.extDispBrightness);
  prefs.putUShort("ed_w", cfg.extDispW);
  prefs.putUShort("ed_h", cfg.extDispH);
  prefs.putUChar("ed_mosi", cfg.extDispSdaMosi);
  prefs.putUChar("ed_sclk", cfg.extDispSclSclk);
  prefs.putUChar("ed_cs", cfg.extDispCs);
  prefs.putUChar("ed_dc", cfg.extDispDc);
  prefs.putUChar("ed_rst", cfg.extDispRst);
  prefs.putUChar("ed_bl", cfg.extDispBl);

  prefs.putUShort("car_sec", cfg.carouselSec);
  prefs.putBool("sc_face", cfg.faceScreenEnabled);
  prefs.putBool("sc_bclk", cfg.bigClockScreenEnabled);
  prefs.putBool("sc_ntp", cfg.ntpScreenEnabled);
  prefs.putBool("sc_chat", cfg.chatScreenEnabled);
  prefs.putString("l_ids", cfg.savedLoraIds);
  prefs.end();
}

#endif
