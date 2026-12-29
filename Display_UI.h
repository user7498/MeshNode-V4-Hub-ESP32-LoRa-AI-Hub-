#ifndef DISPLAY_UI_H
#define DISPLAY_UI_H
#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_ST7735.h>
#include "Config.h"

class MeshGC9A01 : public Adafruit_GFX {
public:
  SPIClass* _spi; int8_t _cs, _dc, _rst;
  MeshGC9A01(SPIClass* s, int8_t cs, int8_t dc, int8_t rst) : Adafruit_GFX(240, 240), _spi(s), _cs(cs), _dc(dc), _rst(rst) {}
  void cmd(uint8_t c) { digitalWrite(_dc, LOW); digitalWrite(_cs, LOW); _spi->transfer(c); digitalWrite(_cs, HIGH); }
  void dat(uint8_t d) { digitalWrite(_dc, HIGH); digitalWrite(_cs, LOW); _spi->transfer(d); digitalWrite(_cs, HIGH); }
  void begin() {
    pinMode(_cs, OUTPUT); digitalWrite(_cs, HIGH); pinMode(_dc, OUTPUT);
    if (_rst >= 0) { pinMode(_rst, OUTPUT); digitalWrite(_rst, HIGH); delay(10); digitalWrite(_rst, LOW); delay(20); digitalWrite(_rst, HIGH); delay(120); }
    _spi->beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
    cmd(0xEF); cmd(0xEB); dat(0x14); cmd(0xFE); cmd(0xEF);
    cmd(0xEB); dat(0x14); cmd(0x84); dat(0x40); cmd(0x85); dat(0xFF);
    cmd(0x86); dat(0xFF); cmd(0x87); dat(0xFF); cmd(0x88); dat(0x0A);
    cmd(0x89); dat(0x21); cmd(0x8A); dat(0x00); cmd(0x8B); dat(0x80);
    cmd(0x8C); dat(0x01); cmd(0x8D); dat(0x01); cmd(0x8E); dat(0xFF);
    cmd(0x8F); dat(0xFF); cmd(0xB6); dat(0x00); dat(0x20);
    cmd(0x36); dat(0x48); cmd(0x3A); dat(0x05);
    cmd(0x90); dat(0x08); dat(0x08); dat(0x08); dat(0x08);
    cmd(0xBD); dat(0x06); cmd(0xBC); dat(0x00);
    cmd(0xFF); dat(0x60); dat(0x01); dat(0x04);
    cmd(0xC3); dat(0x13); cmd(0xC4); dat(0x13); cmd(0xC9); dat(0x22);
    cmd(0xBE); dat(0x11); cmd(0xE1); dat(0x10); dat(0x0E);
    cmd(0xDF); dat(0x21); dat(0x0C); dat(0x02);
    cmd(0xF0); dat(0x45); dat(0x09); dat(0x08); dat(0x08); dat(0x26); dat(0x2A);
    cmd(0xF1); dat(0x43); dat(0x70); dat(0x72); dat(0x36); dat(0x37); dat(0x6F);
    cmd(0xF2); dat(0x45); dat(0x09); dat(0x08); dat(0x08); dat(0x26); dat(0x2A);
    cmd(0xF3); dat(0x43); dat(0x70); dat(0x72); dat(0x36); dat(0x37); dat(0x6F);
    cmd(0xED); dat(0x1B); dat(0x0B); cmd(0xAE); dat(0x77); cmd(0xCD); dat(0x63);
    cmd(0xE8); dat(0x34);
    cmd(0x62); dat(0x18); dat(0x0D); dat(0x71); dat(0xED); dat(0x70); dat(0x70);
    dat(0x18); dat(0x0F); dat(0x71); dat(0xEF); dat(0x70); dat(0x70);
    cmd(0x63); dat(0x18); dat(0x11); dat(0x71); dat(0xF1); dat(0x70); dat(0x70);
    dat(0x18); dat(0x13); dat(0x71); dat(0xF3); dat(0x70); dat(0x70);
    cmd(0x64); dat(0x28); dat(0x29); dat(0xF1); dat(0x01); dat(0xF1); dat(0x00); dat(0x07);
    cmd(0x66); dat(0x3C); dat(0x00); dat(0xCD); dat(0x67); dat(0x45); dat(0x45); dat(0x10); dat(0x00); dat(0x00); dat(0x00);
    cmd(0x67); dat(0x00); dat(0x3C); dat(0x00); dat(0x00); dat(0x00); dat(0x01); dat(0x54); dat(0x10); dat(0x32); dat(0x98);
    cmd(0x74); dat(0x10); dat(0x85); dat(0x80); dat(0x00); dat(0x00); dat(0x4E); dat(0x00);
    cmd(0x98); dat(0x3E); dat(0x07);
    cmd(0x35); cmd(0x21); cmd(0x11); _spi->endTransaction();
    delay(120);
    _spi->beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
    cmd(0x29); _spi->endTransaction();
  }
  void setAddrWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    cmd(0x2A); dat(x0 >> 8); dat(x0); dat(x1 >> 8); dat(x1);
    cmd(0x2B); dat(y0 >> 8); dat(y0); dat(y1 >> 8); dat(y1);
    cmd(0x2C);
  }
  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= _width || y >= _height) return;
    _spi->beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
    setAddrWindow(x, y, x, y);
    digitalWrite(_dc, HIGH); digitalWrite(_cs, LOW);
    _spi->transfer16(color);
    digitalWrite(_cs, HIGH); _spi->endTransaction();
  }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override {
    if (x >= _width || y >= _height || w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; }
    if (x + w > _width) w = _width - x; if (y + h > _height) h = _height - y;
    _spi->beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
    setAddrWindow(x, y, x + w - 1, y + h - 1);
    digitalWrite(_dc, HIGH); digitalWrite(_cs, LOW);
    uint32_t tot = (uint32_t)w * (uint32_t)h;
    while (tot--) _spi->transfer16(color);
    digitalWrite(_cs, HIGH); _spi->endTransaction();
  }
};
#include "NTP_Clock.h"
extern SemaphoreHandle_t i2cMutex;
enum SlideType {
  SLIDE_FACE = 0, SLIDE_STATUS, SLIDE_CLOCK, SLIDE_ANALOG_CLOCK, SLIDE_MATRIX_STATUS,
  SLIDE_ALARM, SLIDE_TIMER, SLIDE_NTP, SLIDE_WIFI, SLIDE_BATTERY, SLIDE_NODES_LIST, SLIDE_LORA_INFO, SLIDE_HOME, SLIDE_EXT_SENSOR, SLIDE_NET, SLIDE_LORA,
  SLIDE_MAP, SLIDE_RADAR, SLIDE_CHAT, SLIDE_CALENDAR, SLIDE_LAUNCHER,
  SLIDE_TRANS_DOWN, SLIDE_TRANS_UP, SLIDE_TRANS_CLOCK_IN, SLIDE_TRANS_CLOCK_OUT,
  SLIDE_TRANS_ACLOCK_IN, SLIDE_TRANS_ACLOCK_OUT,
  SLIDE_TRANS_ALARM_IN, SLIDE_TRANS_ALARM_OUT, SLIDE_TRANS_TIMER_IN, SLIDE_TRANS_TIMER_OUT,
  SLIDE_TRANS_CAL_IN, SLIDE_TRANS_CAL_OUT, SLIDE_TRANS_LNC_IN, SLIDE_TRANS_LNC_OUT,
  SLIDE_TRANS_MTX_IN, SLIDE_TRANS_MTX_OUT, SLIDE_TRANS_CHAT_IN, SLIDE_TRANS_CHAT_OUT,
  SLIDE_TRANS_WTH_IN, SLIDE_TRANS_WTH_OUT, SLIDE_TRANS_NTP_IN, SLIDE_TRANS_NTP_OUT,
  SLIDE_TRANS_LORA_IN, SLIDE_TRANS_LORA_OUT, SLIDE_TRANS_NODES_IN, SLIDE_TRANS_NODES_OUT,
  SLIDE_TRANS_RADAR_IN, SLIDE_TRANS_RADAR_OUT, SLIDE_TRANS_BAT_IN, SLIDE_TRANS_BAT_OUT,
  SLIDE_TRANS_WIFI_IN, SLIDE_TRANS_WIFI_OUT
};

String formatTimeHMBlink() {
  time_t t = getActiveLocalTime();
  bool secOn = ((millis() / 500UL) % 2 == 0);
  if (t <= 0) return secOn ? "--:--" : "-- --";
  struct tm ti; gmtime_r(&t, &ti);
  char b[12]; snprintf(b, sizeof(b), secOn ? "%02d:%02d" : "%02d %02d", ti.tm_hour, ti.tm_min);
  return String(b);
}
struct SlideItem { SlideType type; int loraNodeIdx; uint8_t variant; };
static std::vector<SlideItem> carouselDeck;
static int currentSlideIndex = 0;
static unsigned long lastSlideSwitchMs = 0, currentSlideDurationMs = 5000;
static uint8_t mtxEye0 = 0, mtxEye1 = 1;
static SlideType mtxTargetType = SLIDE_NTP, lastSolidType = SLIDE_NTP;
static int mtxTargetNode = -1, lastSolidNode = -1;
U8G2* intOled = nullptr;
U8G2* extU8g2 = nullptr;
Adafruit_GFX* extTft = nullptr;
SPIClass extSpi(FSPI);
static float eyeCurX = 0.0f, eyeCurY = 0.0f, eyeTgtX = 0.0f, eyeTgtY = 0.0f;
static float eyeCurH = 26.0f, eyeTgtH = 26.0f;
static unsigned long nextEyeMoveMs = 0, nextEyeBlinkMs = 2000, lastEyePhysicsMs = 0;
static uint8_t eyeBlinkPhase = 0, eyeDoubleBlink = 0;
static bool isSleepZzzMode = false;
bool isTransSlide(SlideType t) { return (t >= SLIDE_TRANS_DOWN); }
bool isAnimSlide(SlideType t) {
  return (t == SLIDE_FACE || t == SLIDE_STATUS || t == SLIDE_CLOCK || t == SLIDE_ANALOG_CLOCK ||
          t == SLIDE_ALARM || t == SLIDE_TIMER || t == SLIDE_CALENDAR || isTransSlide(t));
}
uint8_t getEffectiveBrightness(uint8_t baseBr) {
  time_t loc = getActiveLocalTime();
  if (loc > 0) { struct tm ti; gmtime_r(&loc, &ti); if (ti.tm_hour >= 23 || ti.tm_hour < 6) return (uint8_t)max(5, ((int)baseBr * (int)cfg.nightDimPct) / 100); }
  return baseBr;
}
void applyDisplayBrightness() {
  uint8_t intBr = getEffectiveBrightness(cfg.internalOledBrightness), extBr = getEffectiveBrightness(cfg.extDispBrightness);
  if (i2cMutex != nullptr) xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(50));
  if (intOled != nullptr && cfg.internalOledEnabled) intOled->setContrast(intBr);
  if (extU8g2 != nullptr) extU8g2->setContrast(extBr);
  if (i2cMutex != nullptr) xSemaphoreGive(i2cMutex);
  if (extTft != nullptr && cfg.extDispBl > 0 && cfg.extDispBl != 255) analogWrite(cfg.extDispBl, extBr);
}
void rebuildCarousel() {
  carouselDeck.clear();
  bool hasFace = cfg.faceScreenEnabled;
  if (cfg.statusScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_DOWN, -1, 0}); }
    carouselDeck.push_back({SLIDE_STATUS, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_UP, -1, 0});
  }
  if (cfg.alarmEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_ALARM_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_ALARM, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_ALARM_OUT, -1, 0});
  }
  if (cfg.launcherScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_LNC_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_LAUNCHER, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_LNC_OUT, -1, 0});
  }
  if (state.timerRunning && state.timerRemainingSec > 0) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_TIMER_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_TIMER, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_TIMER_OUT, -1, 0});
  }
  if (cfg.calScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_CAL_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_CALENDAR, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_CAL_OUT, -1, 0});
  }
  if (cfg.ntpScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_NTP_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_NTP, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_NTP_OUT, -1, 0});
  }

  if (cfg.wifiSlideEnabled && cfg.radio24Mode < 2) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_WIFI_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_WIFI, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_WIFI_OUT, -1, 0});
  }

  if (cfg.batSlideEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_BAT_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_BATTERY, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_BAT_OUT, -1, 0});
  }

  if (cfg.nodesListSlideEnabled && !state.loraNodes.empty()) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_NODES_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_NODES_LIST, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_NODES_OUT, -1, 0});
  }

  if (cfg.loraInfoSlideEnabled && cfg.loraEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_LORA_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_LORA_INFO, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_LORA_OUT, -1, 0});
  }

  if (cfg.analogClockScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_ACLOCK_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_ANALOG_CLOCK, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_ACLOCK_OUT, -1, 0});
  }

  size_t wStart = carouselDeck.size();
  if (cfg.sensorBaroModel > 0 || cfg.sensorHumModel > 0 || cfg.sensorDs18Pin > 0 || cfg.sensorLightModel > 0 || cfg.sensorWindModel > 0 || cfg.sensorLiqModel > 0) {
    carouselDeck.push_back({SLIDE_HOME, -1, 0});
  }
  for (int i = 0; i < 4; i++) {
    if (cfg.extSens[i].model > 0 && cfg.extSens[i].onScreen) carouselDeck.push_back({SLIDE_EXT_SENSOR, i, 0});
  }
  if (cfg.netWeatherSlideEnabled) {
    ensureDefaultWeatherSrc();
    for (size_t i = 0; i < state.weatherSrc.size(); i++) {
      if (state.weatherSrc[i].onScreen) carouselDeck.push_back({SLIDE_NET, (int)i, 0});
    }
  }
  for (size_t i = 0; i < state.loraNodes.size(); i++) {
    if (state.loraNodes.at(i).selectedForScreen && !state.loraNodes.at(i).isIgnored && !state.loraNodes.at(i).isImported) carouselDeck.push_back({SLIDE_LORA, (int)i, 0});
  }
  if (carouselDeck.size() > wStart && hasFace) {
    carouselDeck.insert(carouselDeck.begin() + wStart, {SLIDE_TRANS_WTH_IN, -1, 0});
    carouselDeck.insert(carouselDeck.begin() + wStart, {SLIDE_FACE, -1, 0});
    carouselDeck.push_back({SLIDE_TRANS_WTH_OUT, -1, 0});
  }

  if (cfg.matrixStatusScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_DOWN, -1, 1}); }
    carouselDeck.push_back({SLIDE_MATRIX_STATUS, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_UP, -1, 1});
  }
  if (cfg.mapScreenEnabled) {
    if (hasFace) carouselDeck.push_back({SLIDE_FACE, -1, 0});
    carouselDeck.push_back({SLIDE_MAP, -1, 0});
  }
  if (cfg.radarScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_RADAR_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_RADAR, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_RADAR_OUT, -1, 0});
  }

  if (cfg.chatScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_CHAT_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_CHAT, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_CHAT_OUT, -1, 0});
  }
  if (carouselDeck.empty()) carouselDeck.push_back({SLIDE_FACE, -1, 0});
  if (currentSlideIndex >= (int)carouselDeck.size()) currentSlideIndex = 0;
}
void drawIcon16x16U8g2(U8G2* d, int x, int y, int id);
String curSysMsgLine1 = "Я В НОРМЕ", curSysMsgLine2 = "";
static int curSysMsgIco16 = -1, curSysTrend = 0, curDiagNodeType = -1;
static bool curDiagNodeOk = true;
void pickNextSystemMessage() {
  curDiagNodeType = -1; curDiagNodeOk = true; state.diagLedTarget = -1; state.diagLedIsErr = false;
  curSysMsgLine2 = ""; curSysMsgIco16 = -1; curSysTrend = 0;
  int roll = random(0, 14);
  if (roll == 0) {
    String base = (state.facePhraseRuntime.length() > 0) ? state.facePhraseRuntime : String(cfg.mascotPhrase);
    base.trim(); curSysMsgLine1 = (base.length() > 0) ? base : "Я В НОРМЕ";
  } else if (roll == 1) {
    bool boxOk = (cfg.loraEnabled ? (state.loraDebug.indexOf("OK") >= 0) : true) && (state.netTimeSynced || state.gpsEpoch > 0);
    curSysMsgLine1 = boxOk ? "Я в норме" : "Я не в норме"; curSysMsgLine2 = boxOk ? "Станция ОК" : "Есть сбой узла";
    curSysMsgIco16 = boxOk ? 5 : 12;
  } else if (roll == 2) {
    bool weOk = (!cfg.aiGatewayEnabled) || (state.pcOnline && state.runtimeAiName.length() > 0);
    curSysMsgLine1 = weOk ? "Мы в норме" : "Мы не в норме"; curSysMsgLine2 = weOk ? "ПК и ИИ на связи" : "Нет связи с ИИ";
    curSysMsgIco16 = weOk ? 14 : 6;
  } else if (roll == 3 && state.unreadMeshMsg) {
    curSysMsgLine1 = "Новое сообщение"; curSysMsgLine2 = "LoRa / MQTT чат"; curSysMsgIco16 = 13;
  } else if (roll == 4 && state.timerRunning && state.timerRemainingSec > 0) {
    char tb[SZ_32]; snprintf(tb, sizeof(tb), "Осталось %02u:%02u", state.timerRemainingSec / 60, state.timerRemainingSec % 60);
    curSysMsgLine1 = "Таймер активен"; curSysMsgLine2 = String(tb); curSysMsgIco16 = 9;
  } else if (roll == 5 && cfg.alarmEnabled) {
    char ab[SZ_32]; snprintf(ab, sizeof(ab), "Установлен %02u:%02u", cfg.alarmHour, cfg.alarmMin);
    curSysMsgLine1 = "Будильник"; curSysMsgLine2 = String(ab); curSysMsgIco16 = 8;
  } else if (roll == 6 && state.pressTrend != 0) {
    curSysMsgLine1 = "Давление"; curSysMsgLine2 = (state.pressTrend == 1) ? "поднялось" : "упало";
    curSysMsgIco16 = 10; curSysTrend = state.pressTrend;
  } else {
    int diagPick = random(0, 8); curDiagNodeType = diagPick;
    if (diagPick == 0) {
      if (cfg.radio24Mode == 1) { curSysMsgLine1 = "Канал BLE"; curDiagNodeOk = true; }
      else if (cfg.radio24Mode == 2) { curSysMsgLine1 = "Канал 2.4 ГГц"; curDiagNodeOk = true; }
      else { curSysMsgLine1 = "Сеть Wi-Fi"; curDiagNodeOk = (WiFi.status() == WL_CONNECTED); }
      curSysMsgIco16 = 1; state.diagLedTarget = 0;
    } else if (diagPick == 1) { curSysMsgLine1 = "Модуль GPS"; curDiagNodeOk = (!cfg.gpsEnabled) || state.gpsHasFix; curSysMsgIco16 = 3; state.diagLedTarget = 1; }
    else if (diagPick == 2) { curSysMsgLine1 = "Время NTP"; curDiagNodeOk = state.netTimeSynced; curSysMsgIco16 = 5; state.diagLedTarget = 2; }
    else if (diagPick == 3) { curSysMsgLine1 = "Радио LoRa"; curDiagNodeOk = (!cfg.loraEnabled) || (state.loraDebug.indexOf("OK") >= 0); curSysMsgIco16 = 0; state.diagLedTarget = 3; }
    else if (diagPick == 4) { curSysMsgLine1 = "Брокер MQTT"; curDiagNodeOk = (!cfg.mqttEnabled) || state.mqttConnected; curSysMsgIco16 = 2; state.diagLedTarget = 4; }
    else if (diagPick == 5) { curSysMsgLine1 = "Телеметрия"; curDiagNodeOk = !isnan(state.homeTemp); curSysMsgIco16 = 10; state.diagLedTarget = 5; }
    else if (diagPick == 6) { curSysMsgLine1 = "Шлюз ПК"; curDiagNodeOk = (!cfg.aiGatewayEnabled) || state.pcOnline; curSysMsgIco16 = 14; state.diagLedTarget = 6; }
    else { curSysMsgLine1 = "ИИ База"; curDiagNodeOk = (!cfg.aiGatewayEnabled) || (state.runtimeAiName.length() > 0); curSysMsgIco16 = 6; state.diagLedTarget = 7; }
    curSysMsgLine2 = (diagPick == 0 && cfg.radio24Mode == 2) ? "Отключен" : (curDiagNodeOk ? "В норме" : "Не в норме");
    state.diagLedIsErr = !curDiagNodeOk;
    if (currentSlideDurationMs < 6000UL) currentSlideDurationMs += 5000UL;
  }
}

static uint32_t ntpSlideVisitCnt = 0;
void nextCarouselSlide() {
  rebuildCarousel();
  if (!carouselDeck.empty()) currentSlideIndex = (currentSlideIndex + 1) % carouselDeck.size();
  lastSlideSwitchMs = millis(); state.diagLedTarget = -1; state.diagLedIsErr = false;
  SlideItem cur = carouselDeck.at(currentSlideIndex);
  if (cur.type == SLIDE_WIFI || cur.type == SLIDE_LORA_INFO || cur.type == SLIDE_NTP || cur.type == SLIDE_HOME || cur.type == SLIDE_EXT_SENSOR || cur.type == SLIDE_NET || cur.type == SLIDE_LORA) { lastSolidType = cur.type; lastSolidNode = cur.loraNodeIdx; }
  if (cur.type == SLIDE_NTP) ntpSlideVisitCnt++;
  unsigned long baseDur = (cfg.carouselSec == 0) ? random(3000, 15001) : ((unsigned long)cfg.carouselSec * 1000UL);
  if (cur.type == SLIDE_STATUS) { currentSlideDurationMs = baseDur; pickNextSystemMessage(); }
  else if (cur.type == SLIDE_TRANS_DOWN || cur.type == SLIDE_TRANS_UP) currentSlideDurationMs = 1800UL;
  else if (cur.type == SLIDE_TRANS_CLOCK_IN || cur.type == SLIDE_TRANS_CLOCK_OUT || cur.type == SLIDE_TRANS_ACLOCK_IN || cur.type == SLIDE_TRANS_ACLOCK_OUT) currentSlideDurationMs = 1500UL;
  else if (cur.type == SLIDE_TRANS_ALARM_IN || cur.type == SLIDE_TRANS_ALARM_OUT) currentSlideDurationMs = 1500UL;
  else if (cur.type == SLIDE_TRANS_TIMER_IN || cur.type == SLIDE_TRANS_TIMER_OUT) currentSlideDurationMs = 1500UL;
  else if (cur.type == SLIDE_TRANS_CAL_IN || cur.type == SLIDE_TRANS_CAL_OUT) currentSlideDurationMs = 2600UL;
  else if (cur.type == SLIDE_TRANS_LNC_IN || cur.type == SLIDE_TRANS_LNC_OUT) currentSlideDurationMs = 2800UL;
  else if (cur.type == SLIDE_TRANS_MTX_IN || cur.type == SLIDE_TRANS_WTH_IN) { currentSlideDurationMs = 2100UL; if (cur.variant == 0) { mtxEye0 = random(0, 2); mtxEye1 = 1 - mtxEye0; } SlideItem nxt = carouselDeck.at((currentSlideIndex + 1) % carouselDeck.size()); mtxTargetType = nxt.type; mtxTargetNode = nxt.loraNodeIdx; }
  else if (cur.type == SLIDE_TRANS_MTX_OUT || cur.type == SLIDE_TRANS_WTH_OUT) { currentSlideDurationMs = 2100UL; mtxTargetType = lastSolidType; mtxTargetNode = lastSolidNode; }
  else if (cur.type == SLIDE_TRANS_NTP_IN || cur.type == SLIDE_TRANS_NTP_OUT) currentSlideDurationMs = 2200UL;
  else if (cur.type == SLIDE_TRANS_LORA_IN || cur.type == SLIDE_TRANS_LORA_OUT) currentSlideDurationMs = 3200UL;
  else if (cur.type == SLIDE_TRANS_NODES_IN || cur.type == SLIDE_TRANS_NODES_OUT) currentSlideDurationMs = 2800UL;
  else if (cur.type == SLIDE_TRANS_RADAR_IN || cur.type == SLIDE_TRANS_RADAR_OUT) currentSlideDurationMs = 2600UL;
  else if (cur.type == SLIDE_TRANS_BAT_IN || cur.type == SLIDE_TRANS_BAT_OUT) currentSlideDurationMs = 2400UL;
  else if (cur.type == SLIDE_TRANS_WIFI_IN || cur.type == SLIDE_TRANS_WIFI_OUT) currentSlideDurationMs = 3200UL;
  else if (cur.type == SLIDE_TRANS_CHAT_IN || cur.type == SLIDE_TRANS_CHAT_OUT) currentSlideDurationMs = 1700UL;
  else currentSlideDurationMs = baseDur;
}
void updateRoboEyesPhysics() {
  unsigned long now = millis();
  if (lastEyePhysicsMs == 0) lastEyePhysicsMs = now;
  float dt = min(0.1f, (now - lastEyePhysicsMs) / 1000.0f); lastEyePhysicsMs = now;
  int mode = cfg.mascotEmotion; isSleepZzzMode = false;
  time_t loc = getActiveLocalTime(); int hr = 12;
  if (loc > 0) { struct tm ti; gmtime_r(&loc, &ti); hr = ti.tm_hour; }
  if (mode == 0) {
    if (hr >= 23 || hr < 5) { mode = 3; isSleepZzzMode = true; }
    else if (hr >= 21 && hr < 23) mode = 2; else if (hr >= 10 && hr < 21) mode = 1; else mode = 2;
  } else if (mode == 3 && (hr >= 23 || hr < 5)) isSleepZzzMode = true;
  float baseH = (mode == 2) ? 13.0f : ((mode == 3) ? 4.0f : ((mode == 4) ? 11.0f : 26.0f));
  if (now >= nextEyeMoveMs) {
    nextEyeMoveMs = now + random(1200, 3600); int dir = random(0, 7);
    eyeTgtX = (dir == 0) ? -16.0f : ((dir == 1) ? 16.0f : ((dir == 2) ? -12.0f : ((dir == 3) ? 12.0f : 0.0f)));
    eyeTgtY = (dir == 2 || dir == 3) ? -6.0f : ((dir == 4) ? 6.0f : 0.0f);
  }
  if (eyeBlinkPhase == 0 && now >= nextEyeBlinkMs) { eyeBlinkPhase = 1; eyeDoubleBlink = (random(0, 4) == 0) ? 1 : 0; }
  if (eyeBlinkPhase == 1) { eyeTgtH = 2.0f; if (eyeCurH <= 3.5f) eyeBlinkPhase = 2; }
  else if (eyeBlinkPhase == 2) {
    eyeTgtH = baseH;
    if (eyeCurH >= baseH - 1.2f) { if (eyeDoubleBlink > 0) { eyeDoubleBlink = 0; eyeBlinkPhase = 1; } else { eyeBlinkPhase = 0; nextEyeBlinkMs = now + random(2400, 5800); } }
  } else eyeTgtH = baseH;
  float ma = 1.0f - expf(-11.0f * dt), ba = 1.0f - expf((eyeBlinkPhase > 0 ? -26.0f : -12.0f) * dt);
  eyeCurX += (eyeTgtX - eyeCurX) * ma; eyeCurY += (eyeTgtY - eyeCurY) * ma; eyeCurH += (eyeTgtH - eyeCurH) * ba;
}
void initDisplays() {
  uint8_t vPin = (cfg.loraVextPin > 0 && cfg.loraVextPin < 49) ? cfg.loraVextPin : 36;
  pinMode(vPin, OUTPUT); digitalWrite(vPin, LOW); delay(90);
  bool wire0Inited = false;
  if (cfg.cleanBootMode && cfg.intOledSda == 0) {
#if CONFIG_IDF_TARGET_ESP32S3
    uint8_t sda = 17, scl = 18, rst = 21;
#elif CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32C6 || CONFIG_IDF_TARGET_ESP32H2
    uint8_t sda = 8, scl = 9, rst = 0;
#else
    uint8_t sda = 21, scl = 22, rst = 0;
#endif
    if (rst > 0) { pinMode(rst, OUTPUT); digitalWrite(rst, LOW); delay(20); digitalWrite(rst, HIGH); delay(30); }
    Wire.end(); Wire.begin(sda, scl);
    Wire.beginTransmission(0x3C); bool f3c = (Wire.endTransmission() == 0);
    Wire.beginTransmission(0x3D); bool f3d = (Wire.endTransmission() == 0);
    if (f3c || f3d) { cfg.intOledSda = sda; cfg.intOledScl = scl; cfg.intOledRst = rst; cfg.internalOledEnabled = true; }
  }
  if (cfg.intOledSda == 0 && cfg.sensorSdaPin > 0) { cfg.intOledSda = cfg.sensorSdaPin; cfg.intOledScl = cfg.sensorSclPin; }
  if (cfg.intOledRst == 0 && cfg.intOledSda == 17) cfg.intOledRst = 21;
  if (cfg.intOledSda > 0 && cfg.intOledScl > 0 && cfg.intOledSda != 255) {
    if (cfg.intOledRst > 0 && cfg.intOledRst != 255) { pinMode(cfg.intOledRst, OUTPUT); digitalWrite(cfg.intOledRst, LOW); delay(20); digitalWrite(cfg.intOledRst, HIGH); delay(35); }
    Wire.end(); Wire.begin(cfg.intOledSda, cfg.intOledScl); Wire.setTimeOut(50);
    bool has3C = false, has3D = false;
    for (int tryI2c = 0; tryI2c < 3; tryI2c++) {
      Wire.beginTransmission(0x3C); has3C = (Wire.endTransmission() == 0);
      Wire.beginTransmission(0x3D); has3D = (Wire.endTransmission() == 0);
      if (has3C || has3D) break;
      delay(40);
    }
    wire0Inited = true;
    if (has3C || has3D) {
      intOled = new U8G2_SSD1306_128X64_NONAME_F_HW_I2C(U8G2_R0, cfg.intOledRst, cfg.intOledScl, cfg.intOledSda);
      if (has3D && !has3C) intOled->setI2CAddress(0x3D * 2);
      intOled->setBusClock(400000); intOled->begin(); intOled->enableUTF8Print();
      if (cfg.internalOledEnabled) { intOled->setPowerSave(0); intOled->setContrast(getEffectiveBrightness(cfg.internalOledBrightness)); }
      else { intOled->clearBuffer(); intOled->sendBuffer(); intOled->setPowerSave(1); }
    } else {
      addSysLog("DISP", "Встроенный OLED не найден на I2C (0x3C/0x3D) — пропущен без ребута");
    }
  }

  if (cfg.extDispBus == 1) {
    if (!wire0Inited) { Wire.begin(cfg.extDispSdaMosi, cfg.extDispSclSclk); Wire.setClock(400000); }
    extU8g2 = (cfg.extDispChip == 1) ? (U8G2*)new U8G2_SH1106_128X64_NONAME_F_HW_I2C(U8G2_R0, cfg.extDispRst) : (U8G2*)new U8G2_SSD1306_128X64_NONAME_F_HW_I2C(U8G2_R0, cfg.extDispRst);
    extU8g2->begin(); extU8g2->enableUTF8Print(); extU8g2->setContrast(getEffectiveBrightness(cfg.extDispBrightness));
  } else if (cfg.extDispBus == 2) {
    if (cfg.extDispBl > 0 && cfg.extDispBl != 255) { pinMode(cfg.extDispBl, OUTPUT); analogWrite(cfg.extDispBl, getEffectiveBrightness(cfg.extDispBrightness)); }
    if (cfg.extDispChip == 0 || cfg.extDispChip == 1) {
      extU8g2 = new U8G2_SSD1306_128X64_NONAME_F_4W_HW_SPI(U8G2_R0, cfg.extDispCs, cfg.extDispDc, cfg.extDispRst);
      extU8g2->begin(); extU8g2->enableUTF8Print(); extU8g2->setContrast(getEffectiveBrightness(cfg.extDispBrightness));
    } else if (cfg.extDispChip == 3) {
      extSpi.begin(cfg.extDispSclSclk, -1, cfg.extDispSdaMosi, cfg.extDispCs);
      Adafruit_ST7735* t35 = new Adafruit_ST7735(&extSpi, cfg.extDispCs, cfg.extDispDc, cfg.extDispRst); t35->initR(INITR_BLACKTAB); t35->setRotation(1); extTft = t35;
    } else if (cfg.extDispChip == 4) {
      extSpi.begin(cfg.extDispSclSclk, -1, cfg.extDispSdaMosi, cfg.extDispCs);
      MeshGC9A01* gc = new MeshGC9A01(&extSpi, cfg.extDispCs, cfg.extDispDc, cfg.extDispRst); gc->begin(); extTft = gc;
    } else {
      extSpi.begin(cfg.extDispSclSclk, -1, cfg.extDispSdaMosi, cfg.extDispCs);
      Adafruit_ST7789* t89 = new Adafruit_ST7789(&extSpi, cfg.extDispCs, cfg.extDispDc, cfg.extDispRst); t89->init(cfg.extDispW, cfg.extDispH); t89->setRotation(1); extTft = t89;
    }

  } else if (cfg.extDispBus == 3) Serial2.begin(115200, SERIAL_8N1, cfg.extDispSclSclk, cfg.extDispSdaMosi);
  ensureDefaultWeatherSrc();
  rebuildCarousel();
}

void drawRoboEyesU8g2(U8G2* d) {
  if (state.voiceListening) {
    d->drawRFrame(24, 14, 30, 30, 5); d->drawRBox(34, 24, 10, 10, 2); d->drawHLine(58, 42, 12);
    d->drawRFrame(76, 22, 22, 22, 4); d->drawRBox(84, 30, 6, 6, 1); return;
  }
  if (isSleepZzzMode) {
    d->drawBox(23, 35, 30, 3); d->drawBox(75, 35, 30, 3);
    int ph = (millis() / 350UL) % 6; d->setFont(u8g2_font_5x7_tr);
    if (ph >= 1) d->drawStr(96, 26, "z"); if (ph >= 2) d->drawStr(103, 19, "z"); if (ph >= 3) d->drawStr(111, 12, "Z"); return;
  }
  int ox = (int)lroundf(eyeCurX), oy = (int)lroundf(eyeCurY), h = max(2, (int)lroundf(eyeCurH)), w = 30, r = min(6, h / 2);
  int lx = 38 + ox - (w / 2), rx = 90 + ox - (w / 2), y = 32 + oy - (h / 2);
  d->drawRBox(lx, y, w, h, r); d->drawRBox(rx, y, w, h, r);
  if ((cfg.mascotEmotion == 4 || state.alarmRinging || state.timerRinging) && h > 8) {
    d->setDrawColor(0); d->drawTriangle(lx, y, lx + w, y, lx + w, y + 7); d->drawTriangle(rx, y, rx + w, y, rx, y + 7); d->setDrawColor(1);
  }
}
void drawWeatherIconU8g2(U8G2* d, int x, int y, int wCode) {
  if (wCode < 0) return;
  if (wCode == 0) { d->drawCircle(x + 8, y + 8, 4); d->drawVLine(x + 8, y + 1, 2); d->drawVLine(x + 8, y + 14, 2); d->drawHLine(x + 1, y + 8, 2); d->drawHLine(x + 14, y + 8, 2); }
  else if (wCode >= 1 && wCode <= 3) { d->drawDisc(x + 6, y + 8, 3); d->drawDisc(x + 11, y + 7, 4); d->drawBox(x + 5, y + 8, 9, 4); }
  else if ((wCode >= 51 && wCode <= 67) || (wCode >= 80 && wCode <= 82)) { d->drawDisc(x + 6, y + 6, 3); d->drawDisc(x + 11, y + 5, 3); d->drawLine(x + 6, y + 11, x + 4, y + 15); d->drawLine(x + 11, y + 11, x + 9, y + 15); }
  else if ((wCode >= 71 && wCode <= 77) || (wCode >= 85 && wCode <= 86)) { d->drawVLine(x + 8, y + 2, 13); d->drawHLine(x + 2, y + 8, 13); d->drawLine(x + 4, y + 4, x + 12, y + 12); d->drawLine(x + 12, y + 4, x + 4, y + 12); }
  else { d->drawHLine(x + 2, y + 5, 12); d->drawHLine(x + 4, y + 9, 10); d->drawHLine(x + 2, y + 13, 12); }
}
void drawWindWidgetU8g2(U8G2* d, float spd, int deg) {
  if (isnan(spd) || deg < 0) return;
  int toDeg = (deg + 180) % 360;
  const char* dirs[8] = {"С", "СВ", "В", "ЮВ", "Ю", "ЮЗ", "З", "СЗ"};
  int sec = ((toDeg + 22) % 360) / 45;
  float rad = toDeg * 0.0174533f;
  int cx = 82, cy = 43;
  int tx = cx + (int)lroundf(sinf(rad) * 4.0f);
  int ty = cy - (int)lroundf(cosf(rad) * 4.0f);
  int bx = cx - (int)lroundf(sinf(rad) * 4.0f);
  int by = cy + (int)lroundf(cosf(rad) * 4.0f);
  d->drawLine(bx, by, tx, ty);
  d->drawLine(tx, ty, tx - (int)lroundf(sinf(rad - 0.55f) * 3.5f), ty + (int)lroundf(cosf(rad - 0.55f) * 3.5f));
  d->drawLine(tx, ty, tx - (int)lroundf(sinf(rad + 0.55f) * 3.5f), ty + (int)lroundf(cosf(rad + 0.55f) * 3.5f));
  d->setFont(u8g2_font_5x7_t_cyrillic);
  d->drawUTF8(90, 46, dirs[sec]);
  char sb[16];
  if (spd >= 10.0f) snprintf(sb, sizeof(sb), "%.0fм/с", spd);
  else snprintf(sb, sizeof(sb), "%.1fм/с", spd);
  d->drawUTF8(76, 58, sb);
}
void applyIconState(U8G2* d, int x, int y, int w, int h, int st) {
  if ((st == 0) || (st == 2 && ((millis() / 400UL) % 2 == 0))) { d->setDrawColor(2); d->drawRBox(x, y, w, h, 2); d->setDrawColor(1); }
}
void drawRightStatusBar(U8G2* d) {
  d->drawVLine(111, 0, 64); int x = 113;
  if (state.unreadMeshMsg) { d->drawFrame(x + 2, 2, 10, 6); d->drawLine(x + 2, 2, x + 6, 5); d->drawLine(x + 11, 2, x + 7, 5); applyIconState(d, x, 0, 14, 10, 2); }
  if ((millis() - lastSlideSwitchMs) < (currentSlideDurationMs / 2UL)) {
    d->drawBox(x + 4, 14, 6, 4); d->drawVLine(x + 5, 12, 2); d->drawVLine(x + 8, 12, 2); d->drawVLine(x + 7, 18, 2); applyIconState(d, x, 11, 14, 10, state.usbPresent ? 0 : 1);
    d->drawFrame(x + 2, 23, 10, 6); d->drawVLine(x + 5, 23, 6); d->drawVLine(x + 8, 23, 6); d->drawHLine(x + 2, 26, 10); applyIconState(d, x, 21, 14, 10, (state.solarPct > 5) ? 0 : 1);
    d->drawFrame(x + 2, 34, 9, 6); d->drawBox(x + 11, 36, 2, 2);
    if (state.batCharging && state.batPct < 99) {
      if ((millis() / 500UL) % 2 == 0) {
        d->drawLine(x + 7, 34, x + 5, 37); d->drawLine(x + 5, 37, x + 8, 37); d->drawLine(x + 8, 37, x + 6, 39);
      }
    } else if (state.batPct >= 0) {
      int fw = (state.batPct >= 99) ? 7 : min(7, (state.batPct * 7 + 50) / 100);
      if (fw > 0) d->drawBox(x + 3, 35, fw, 4);
    }
    applyIconState(d, x, 32, 14, 10, (state.batPct >= 0) ? 0 : 1);
    bool wfOk = (cfg.radio24Mode == 1) || (WiFi.status() == WL_CONNECTED);
    if (cfg.radio24Mode == 1) {
      d->drawVLine(x + 7, 43, 8); d->drawLine(x + 7, 43, x + 10, 45); d->drawLine(x + 10, 45, x + 4, 49);
      d->drawLine(x + 7, 50, x + 10, 48); d->drawLine(x + 10, 48, x + 4, 45);
    } else {
      d->drawLine(x + 5, 44, x + 6, 49); d->drawLine(x + 6, 49, x + 7, 46); d->drawLine(x + 7, 46, x + 8, 49); d->drawLine(x + 8, 49, x + 9, 44);
      d->drawLine(x + 3, 45, x + 3, 48); d->drawLine(x + 1, 44, x + 1, 49);
      d->drawLine(x + 11, 45, x + 11, 48); d->drawLine(x + 13, 44, x + 13, 49);
    }
    applyIconState(d, x, 42, 14, 10, wfOk ? 0 : 1);
    d->drawVLine(x + 6, 54, 6); d->drawVLine(x + 7, 54, 6); d->drawDisc(x + 6, 60, 2); applyIconState(d, x, 53, 14, 10, !isnan(state.homeTemp) ? 0 : 1);
  } else {
    d->drawVLine(x + 6, 13, 6); d->drawHLine(x + 6, 18, 3);
    d->drawLine(x + 4, 14, x + 4, 17); d->drawLine(x + 2, 13, x + 2, 18);
    d->drawLine(x + 10, 14, x + 10, 17); d->drawLine(x + 12, 13, x + 12, 18);
    applyIconState(d, x, 11, 14, 10, (cfg.loraEnabled && state.loraDebug.indexOf("OK") >= 0) ? 0 : 1);
    d->drawCircle(x + 8, 23, 6, U8G2_DRAW_LOWER_LEFT);
    d->drawHLine(x + 7, 29, 6); d->drawPixel(x + 6, 28); d->drawPixel(x + 11, 28);
    d->drawLine(x + 2, 23, x + 10, 27);
    d->drawLine(x + 8, 26, x + 11, 23);
    applyIconState(d, x, 21, 14, 10, state.gpsHasFix ? 0 : 1);
    d->drawVLine(x + 1, 36, 5); d->drawVLine(x + 5, 36, 5); d->drawLine(x + 1, 36, x + 3, 38); d->drawLine(x + 5, 36, x + 3, 38);
    d->drawCircle(x + 7, 37, 4, U8G2_DRAW_UPPER_RIGHT); d->drawCircle(x + 7, 37, 6, U8G2_DRAW_UPPER_RIGHT);
    applyIconState(d, x, 32, 14, 10, state.mqttConnected ? 0 : 1);
    d->drawFrame(x + 2, 43, 10, 6); d->drawHLine(x + 1, 50, 12); applyIconState(d, x, 42, 14, 10, state.pcOnline ? 0 : 1);
    d->drawRFrame(x + 2, 54, 10, 7, 2); d->drawBox(x + 4, 56, 2, 2); d->drawBox(x + 8, 56, 2, 2); applyIconState(d, x, 53, 14, 10, (state.runtimeAiName.length() > 0) ? 0 : 1);
  }
}
String formatDateDow(time_t t) {
  if (t <= 0) return "--.--.---- | --";
  struct tm ti; gmtime_r(&t, &ti);
  const char* dRu[7] = { "ВС", "ПН", "ВТ", "СР", "ЧТ", "ПТ", "СБ" };
  const char* dEn[7] = { "SU", "MO", "TU", "WE", "TH", "FR", "SA" };
  char b[SZ_32]; snprintf(b, sizeof(b), "%02d.%02d.%04d | %s", ti.tm_mday, ti.tm_mon + 1, ti.tm_year + 1900, (cfg.uiLang == 1 ? dEn : dRu)[ti.tm_wday % 7]);
  return String(b);
}
void drawStaticContentU8g2(U8G2* d, SlideType tp, int nodeIdx) {
  if (tp == SLIDE_NTP) {
    d->setFont(u8g2_font_6x12_t_cyrillic);
    d->drawUTF8(0, 11, "NTP");
    String hdrTm = "|" + formatTimeHMBlink();
    d->drawUTF8(108 - d->getUTF8Width(hdrTm.c_str()), 11, hdrTm.c_str());
    d->drawHLine(0, 13, 108);

    time_t tArr[5]; const char* sNames[5]; int cnt = 0; int actIdx = -1;
    auto pushSrc = [&](const char* nm, time_t ep, bool isAct) {
      if (isAct && actIdx < 0) actIdx = cnt;
      sNames[cnt] = nm; tArr[cnt] = ep; cnt++;
    };
    pushSrc("GPS",  (getCurrentGpsEpoch() > 0)  ? (getCurrentGpsEpoch() + cfg.gmtOffsetSec)  : 0, getCurrentGpsEpoch() > 0);
    pushSrc("LoRa", (getCurrentLoraEpoch() > 0) ? (getCurrentLoraEpoch() + cfg.gmtOffsetSec) : 0, getCurrentGpsEpoch() == 0 && getCurrentNetEpoch() == 0 && getCurrentLoraEpoch() > 0);
    pushSrc("NTP",  (getCurrentNetEpoch() > 0)  ? (getCurrentNetEpoch() + cfg.gmtOffsetSec)  : 0, getCurrentGpsEpoch() == 0 && getCurrentNetEpoch() > 0);
    if (state.ds3231Present || getCurrentRtcEpoch() > 0) {
      pushSrc("RTC", (getCurrentRtcEpoch() > 0) ? (getCurrentRtcEpoch() + cfg.gmtOffsetSec) : 0, false);
    }
    pushSrc(cfg.uiLang == 1 ? "ME" : "Я", getActiveLocalTime(), actIdx < 0);

    const int areaTop = 15, areaH = 49, rowH = 16;
    int totH = cnt * rowH;
    unsigned long el = millis() - lastSlideSwitchMs;
    int scrollPx = (totH > areaH) ? ((int)((el * 11UL) / 1000UL) % totH) : 0;

    d->setClipWindow(0, areaTop, 109, 64);
    for (int pass = 0; pass < 2; pass++) {
      for (int i = 0; i < cnt; i++) {
        int yTop = areaTop + pass * totH + i * rowH - scrollPx;
        if (yTop > 64 || yTop + rowH < areaTop) continue;
        int yBase = yTop + 12;
        d->drawUTF8(1, yBase, sNames[i]);
        if (i == actIdx) {
          int xA = 1 + d->getUTF8Width(sNames[i]) + 12;
          d->drawTriangle(xA, yBase - 8, xA, yBase, xA + 5, yBase - 4);
        }
        String ts = formatTimeHMS(tArr[i]);
        d->drawUTF8(107 - d->getUTF8Width(ts.c_str()), yBase, ts.c_str());
        d->drawHLine(0, yTop + rowH - 1, 108);
      }
    }
    d->setMaxClipWindow();
  }
 else if (tp == SLIDE_HOME || tp == SLIDE_EXT_SENSOR || tp == SLIDE_NET || (tp == SLIDE_LORA && nodeIdx >= 0 && nodeIdx < (int)state.loraNodes.size())) {
    const char* zRu[6] = { "", "(дом) ", "(улица) ", "(внутри) ", "(снаружи) ", "(авто) " };
    const char* zEn[6] = { "", "(home) ", "(street) ", "(inside) ", "(outside) ", "(car) " };
    auto getZ = [&](uint8_t z) -> String { return (z < 6) ? String(cfg.uiLang == 1 ? zEn[z] : zRu[z]) : ""; };
    String src = "";
    if (tp == SLIDE_HOME) {
      uint8_t hz = (cfg.weatherZone < 5) ? (cfg.weatherZone + 1) : 1;
      src = getZ(hz) + ((cfg.uiLang == 1) ? "Sensors" : "Датчики");
    } else if (tp == SLIDE_EXT_SENSOR && nodeIdx >= 0 && nodeIdx < 4) {
      String al = String(cfg.extSens[nodeIdx].alias); al.trim();
      if (al.length() == 0) al = "I2C #" + String(nodeIdx + 1);
      src = getZ(cfg.extSens[nodeIdx].zone) + al;
    } else if (tp == SLIDE_NET) {
      int wIdx = (nodeIdx >= 0 && nodeIdx < (int)state.weatherSrc.size()) ? nodeIdx : 0;
      String cNm = (!state.weatherSrc.empty()) ? String(state.weatherSrc[wIdx].city) : String("Москва");
      cNm.trim(); if (cNm.length() == 0) cNm = "Сеть";
      const char* prNm[8] = {"Open-Meteo", "Яндекс", "WeatherAPI", "MET Norway", "Gismeteo", "OpenWeather", "Custom", "MSN"};
      uint8_t pId = (!state.weatherSrc.empty() && state.weatherSrc[wIdx].provider < 8) ? state.weatherSrc[wIdx].provider : 0;
      src = cNm + " " + String(prNm[pId]);
    }

 else {
      const LoraNodeData &n = state.loraNodes.at(nodeIdx);
      String nm = (n.aliasName.length() > 0) ? n.aliasName : n.shortName;
      src = getZ(n.zoneTag) + nm;
    }

    d->setFont(u8g2_font_6x12_t_cyrillic);
    String tm = "|" + formatTimeHMBlink();
    int tmW = d->getUTF8Width(tm.c_str()), winW = 106 - tmW;
    d->drawUTF8(108 - tmW, 11, tm.c_str());
    unsigned long cSec = (state.net24ConnStartMs > 0) ? ((millis() - state.net24ConnStartMs) / 1000UL) : 0;
    String pref = (cfg.uiLang == 1) ? "Weather: " : "Погода: ";
    String fullS = pref + src;
    int fullW = d->getUTF8Width(fullS.c_str()), srcW = d->getUTF8Width(src.c_str());
    d->setClipWindow(0, 0, winW, 13);
    unsigned long elW = millis() - lastSlideSwitchMs;
    int sh = (elW > 700UL) ? (int)((elW - 700UL) / 42UL) : 0;
    if (sh < fullW + 14) {
      d->drawUTF8(1 - sh, 11, fullS.c_str());
      if (sh + winW > fullW + 14) d->drawUTF8(1 - sh + fullW + 14, 11, src.c_str());
    } else {
      int sh2 = (sh - (fullW + 14)) % (srcW + 14);
      d->drawUTF8(1 - sh2, 11, src.c_str());
      d->drawUTF8(1 - sh2 + srcW + 14, 11, src.c_str());
    }
    d->setMaxClipWindow(); d->drawHLine(0, 14, 108);
    if (tp == SLIDE_HOME) {
      d->setFont(u8g2_font_10x20_tf); d->drawUTF8(0, 38, fmtTemp(state.homeTemp).c_str());
      d->drawTriangle(94, 22, 87, 28, 101, 28); d->drawFrame(89, 28, 11, 8); d->drawBox(93, 31, 3, 5);
      d->setFont(u8g2_font_6x12_t_cyrillic); d->drawUTF8(0, 58, ("H:" + (isnan(state.homeHum) ? "--" : String(state.homeHum, 0) + "%") + " " + fmtPress(state.homePress)).c_str());
    } else if (tp == SLIDE_EXT_SENSOR && nodeIdx >= 0 && nodeIdx < 4) {
      d->setFont(u8g2_font_10x20_tf); d->drawUTF8(0, 38, fmtTemp(state.extTemp[nodeIdx]).c_str());
      String ageS = "!НЕТ";
      if (state.extLastMs[nodeIdx] > 0) { unsigned long m = (millis() - state.extLastMs[nodeIdx]) / 60000UL; ageS = (m == 0) ? "<1м" : (String(m) + "м"); }
      d->setFont(u8g2_font_6x12_t_cyrillic);
      d->drawUTF8(106 - d->getUTF8Width(ageS.c_str()), 36, ageS.c_str());
      String bot = "H:" + (isnan(state.extHum[nodeIdx]) ? "--" : String(state.extHum[nodeIdx], 0) + "%");
      if (!isnan(state.extPress[nodeIdx])) bot += " " + fmtPress(state.extPress[nodeIdx]);
      d->drawUTF8(0, 58, bot.c_str());
    } else if (tp == SLIDE_NET) {
      int wIdx = (nodeIdx >= 0 && nodeIdx < (int)state.weatherSrc.size()) ? nodeIdx : 0;
      float wT = (!state.weatherSrc.empty()) ? state.weatherSrc[wIdx].temp : state.netTemp;
      float wH = (!state.weatherSrc.empty()) ? state.weatherSrc[wIdx].hum : state.netHum;
      float wP = (!state.weatherSrc.empty()) ? state.weatherSrc[wIdx].press : state.netPress;
      int wC = (!state.weatherSrc.empty()) ? state.weatherSrc[wIdx].wCode : state.netWeatherCode;
      float wS = (!state.weatherSrc.empty()) ? state.weatherSrc[wIdx].windSpd : state.netWindSpeed;
      int wD = (!state.weatherSrc.empty()) ? state.weatherSrc[wIdx].windDir : state.netWindDir;
      d->setFont(u8g2_font_10x20_tf); d->drawUTF8(0, 38, fmtTemp(wT).c_str()); drawWeatherIconU8g2(d, 86, 20, wC);
      d->setFont(u8g2_font_6x12_t_cyrillic); d->drawUTF8(0, 58, ("H:" + (isnan(wH) ? "--" : String(wH, 0) + "%") + " " + fmtPress(wP)).c_str());
      drawWindWidgetU8g2(d, wS, wD);
    }
 else {

      const LoraNodeData &n = state.loraNodes.at(nodeIdx);
      d->setFont(u8g2_font_10x20_tf); d->drawUTF8(0, 38, fmtTemp(n.temp).c_str());
      String ageStr = "!НЕТ";
      if (n.lastMeteoMs > 0) {
        unsigned long mins = (millis() - n.lastMeteoMs) / 60000UL;
        ageStr = (mins == 0) ? "<1м" : ((mins < 60) ? (String(mins) + "м") : ">1ч");
      }
      bool rightUsed = false;
      if (!isnan(n.wind) && n.windDir >= 0) { drawWindWidgetU8g2(d, n.wind, n.windDir); rightUsed = true; }
      else if (!isnan(n.light)) {
        d->setFont(u8g2_font_5x7_t_cyrillic);
        d->drawUTF8(76, 36, (String((int)n.light) + "lx").c_str()); rightUsed = true;
      } else {
        d->setFont(u8g2_font_6x12_t_cyrillic);
        d->drawUTF8(106 - d->getUTF8Width(ageStr.c_str()), 36, ageStr.c_str());
      }
      String bot = "H:" + (isnan(n.hum) ? "--" : String(n.hum, 0) + "%");
      if (!isnan(n.press)) bot += " " + fmtPress(n.press);
      if (n.batPct > 100) bot += " АКБ:Сеть";
      else if (n.batPct >= 0) bot += " АКБ:" + String(n.batPct) + "%";
      if (!isnan(n.liquid)) bot += " Ур:" + String((int)n.liquid) + "%";
      if (rightUsed) bot += " Актуал:" + ageStr;
      d->setFont(u8g2_font_6x12_t_cyrillic);
      int maxW = (!isnan(n.wind) && n.windDir >= 0) ? 74 : 106;
      int tw = d->getUTF8Width(bot.c_str()); d->setClipWindow(0, 46, maxW, 64);
      if (tw <= maxW) d->drawUTF8(0, 58, bot.c_str());
      else { int sh = ((millis() - lastSlideSwitchMs) / 45UL) % (tw + 16); d->drawUTF8(0 - sh, 58, bot.c_str()); d->drawUTF8(0 - sh + tw + 16, 58, bot.c_str()); }
      d->setMaxClipWindow();
    }
  } else if (tp == SLIDE_WIFI) {
    auto fmtDur = [](unsigned long sec) -> String {
      char b[16];
      if (sec < 3600UL) snprintf(b, sizeof(b), "%02lu:%02luс", sec / 60UL, sec % 60UL);
      else snprintf(b, sizeof(b), "%02lu:%02luч", sec / 3600UL, (sec % 3600UL) / 60UL);
      return String(b);
    };
    auto drawScrollRow3 = [&](const String &txt, bool doScroll) {
      d->setClipWindow(0, 46, 108, 63);
      int tw = d->getUTF8Width(txt.c_str());
      if (!doScroll || tw <= 108) d->drawUTF8(0, 58, txt.c_str());
      else {
        int sh = ((millis() - lastSlideSwitchMs) / 40UL) % (tw + 18);
        d->drawUTF8(0 - sh, 58, txt.c_str());
        d->drawUTF8(0 - sh + tw + 18, 58, txt.c_str());
      }
      d->setMaxClipWindow();
    };
    d->setFont(u8g2_font_6x12_t_cyrillic);
    String tm = "|" + formatTimeHMBlink();
    int tmW = d->getUTF8Width(tm.c_str()), winW = 106 - tmW;
    d->drawUTF8(108 - tmW, 11, tm.c_str());
    unsigned long cSec = (state.net24ConnStartMs > 0) ? ((millis() - state.net24ConnStartMs) / 1000UL) : 0;
    if (cfg.radio24Mode == 1) {
      bool advOn = (state.bleAdvUntilMs > millis());
      d->drawUTF8(0, 11, state.bleClientConnected ? "BLE: ПОДКЛ." : (advOn ? "BLE: ПОИСК" : "BLE: СКРЫТ"));
      d->drawHLine(0, 13, 108);
      String myBle = "Mesh_" + String(cfg.nodeShortName);
      d->drawUTF8(0, 26, myBle.c_str());
      String rssiL = (state.bleClientConnected && state.bleRssi != 0) ? ("RSSI:" + String(state.bleRssi)) : "RSSI:--";
      String durR = state.bleClientConnected ? fmtDur(cSec) : "00:00с";
      d->drawUTF8(0, 42, rssiL.c_str());
      d->drawUTF8(108 - d->getUTF8Width(durR.c_str()), 42, durR.c_str());
      uint64_t m = ESP.getEfuseMac();
      char macB[24]; snprintf(macB, sizeof(macB), "%02X:%02X:%02X:%02X:%02X:%02X", (uint8_t)m, (uint8_t)(m>>8), (uint8_t)(m>>16), (uint8_t)(m>>24), (uint8_t)(m>>32), (uint8_t)(m>>40));
      if (!state.bleClientConnected) drawScrollRow3("MAC:" + String(macB), true);
      else {
        String pNm = state.blePeerName.length() > 0 ? state.blePeerName : "Пульт";
        String pMc = state.blePeerMac.length() > 0 ? state.blePeerMac : "--";
        drawScrollRow3("Клиентов:1 | Моё:" + myBle + " | Мой MAC:" + String(macB) + " | База:" + pNm + " | MAC базы:" + pMc, true);
      }
    } else {
      bool isAp = (WiFi.getMode() & WIFI_AP) && (WiFi.status() != WL_CONNECTED);
      bool isSt = (WiFi.status() == WL_CONNECTED);
      int apCli = isAp ? WiFi.softAPgetStationNum() : 0;
      d->drawUTF8(0, 11, isAp ? "WI-FI: AP" : (isSt ? "WI-FI: ПОДКЛ." : "WI-FI: ПОИСК"));
      d->drawHLine(0, 13, 108);
      String ipS = isAp ? WiFi.softAPIP().toString() : state.ipAddress;
      d->drawUTF8(0, 26, ("IP:" + ipS).c_str());
      String rssiL = isSt ? ("RSSI:" + String(WiFi.RSSI())) : "RSSI:--";
      String durR = (isSt || (isAp && apCli > 0)) ? fmtDur(cSec) : "00:00с";
      d->drawUTF8(0, 42, rssiL.c_str());
      d->drawUTF8(108 - d->getUTF8Width(durR.c_str()), 42, durR.c_str());
      String myMac = WiFi.macAddress();
      if (isSt) {
        drawScrollRow3("STA:" + WiFi.SSID() + " | GW:" + WiFi.gatewayIP().toString() + " | BSSID:" + WiFi.BSSIDstr() + " | Мой MAC:" + myMac, true);
      } else if (isAp && apCli > 0) {
        drawScrollRow3("Клиентов:" + String(apCli) + " | AP:" + String(cfg.apSsid) + " | GW:" + WiFi.softAPIP().toString() + " | Мой MAC:" + myMac, true);
      } else {
        drawScrollRow3("MAC:" + myMac, true);
      }
    }

  } else if (tp == SLIDE_BATTERY) {
    auto fmtDur = [](unsigned long sec) -> String {
      char b[16];
      if (sec < 3600UL) snprintf(b, sizeof(b), "%02lu:%02luс", sec / 60UL, sec % 60UL);
      else snprintf(b, sizeof(b), "%02lu:%02luч", sec / 3600UL, (sec % 3600UL) / 60UL);
      return String(b);
    };
    bool extPwr = (state.usbPresent || state.batCharging || state.solarPct > 10);
    bool solOn = (state.solarPct > 10 && !state.usbPresent);
    d->setFont(u8g2_font_6x12_t_cyrillic);
    String stB = extPwr ? (solOn ? "СОЛНЦЕ ⚡" : ((state.batPct >= 100 || state.batPct < 0) ? "СЕТЬ 100%" : "ЗАРЯДКА")) : "ОТ АКБ";
    d->drawUTF8(0, 11, stB.c_str());
    String tm = "|" + formatTimeHMBlink();
    d->drawUTF8(108 - d->getUTF8Width(tm.c_str()), 11, tm.c_str());
    d->drawHLine(0, 14, 108);
    if (extPwr) {
      if (solOn) { // Батарейка с молнией (Solar)
        d->drawFrame(2, 20, 20, 11); d->drawBox(22, 23, 2, 5);
        d->drawLine(13, 21, 9, 25); d->drawHLine(9, 25, 6); d->drawLine(14, 25, 10, 29);
      } else { // Вилка 220V/USB
        d->drawVLine(6, 19, 4); d->drawVLine(12, 19, 4); d->drawBox(4, 23, 11, 6); d->drawVLine(9, 29, 4);
      }
    } else { // Батарея на 7 полосок
      d->drawFrame(2, 20, 24, 11); d->drawBox(26, 23, 2, 5);
      int bars = (state.batPct >= 0) ? constrain((state.batPct * 7 + 50) / 100, 0, 7) : 0;
      for (int b = 0; b < bars; b++) d->drawBox(4 + b * 3, 22, 2, 7);
    }
    d->setFont(u8g2_font_7x14B_tr);
    String bMain = (state.batPct >= 0) ? (String(state.batPct) + "% " + String(state.batVolts, 2) + "V") : (extPwr ? "USB 5.0V" : "NO BAT");
    d->drawStr(31, 30, bMain.c_str());
    d->setFont(u8g2_font_5x7_t_cyrillic);
    bool alt3s = (((millis() - lastSlideSwitchMs) / 3000UL) % 2 == 1);
    String tLine = "";
    if (extPwr) {
      unsigned long totSec = (state.batChgStartMs > 0) ? ((millis() - state.batChgStartMs) / 1000UL) : 0;
      if (state.batPct >= 100 && state.batFullReachedMs > 0 && !alt3s) {
        unsigned long fullSec = (state.batFullReachedMs >= state.batChgStartMs) ? ((state.batFullReachedMs - state.batChgStartMs) / 1000UL) : totSec;
        tLine = "Заряжен за: " + fmtDur(fullSec);
      } else {
        tLine = "На питании: " + fmtDur(totSec);
      }
    } else {
      unsigned long disSec = (state.batDischStartMs > 0) ? ((millis() - state.batDischStartMs) / 1000UL) : 0;
      bool lowBat = (state.batPct >= 0 && state.batPct <= 15);
      if (lowBat && alt3s) {
        unsigned long remSec = 0;
        if (state.batDischStartPct > state.batPct && disSec > 30) {
          remSec = (unsigned long)state.batPct * disSec / (unsigned long)(state.batDischStartPct - state.batPct);
        } else if (state.batPct > 0) remSec = (unsigned long)state.batPct * 300UL;
        tLine = "Осталось: ~" + String(remSec) + "с (" + fmtDur(remSec) + ")";
      } else {
        tLine = "От АКБ: " + fmtDur(disSec);
      }
    }
    d->drawUTF8(0, 46, tLine.c_str());
    String extS = "Sol:" + (state.solarPct >= 0 ? String(state.solarPct) + "%" : "--") + " Ext:" + (state.extBatVolts > 1.0f ? String(state.extBatVolts, 1) + "V" : "--");
    d->drawStr(0, 58, extS.c_str());
  } else if (tp == SLIDE_NODES_LIST) {
    d->setFont(u8g2_font_6x12_t_cyrillic);
    d->drawUTF8(0, 11, cfg.uiLang == 1 ? "NODES" : "НОДЫ");
    String tm = "|" + formatTimeHMBlink();
    d->drawUTF8(108 - d->getUTF8Width(tm.c_str()), 11, tm.c_str());
    d->drawHLine(0, 13, 108); d->drawVLine(54, 14, 50);
    std::vector<int> idx;
    for (int i = 0; i < (int)state.loraNodes.size(); i++) if (!state.loraNodes[i].isIgnored) idx.push_back(i);
    std::sort(idx.begin(), idx.end(), [&](int a, int b) {
      unsigned long aa = state.loraNodes[a].lastSeen > 0 ? (millis() - state.loraNodes[a].lastSeen) / 1000UL : 9999999UL;
      unsigned long bb = state.loraNodes[b].lastSeen > 0 ? (millis() - state.loraNodes[b].lastSeen) / 1000UL : 9999999UL;
      if (aa != bb) return aa < bb;
      return state.loraNodes[a].lastSeenEpoch > state.loraNodes[b].lastSeenEpoch;
    });
    bool showBars = ((millis() - lastSlideSwitchMs) >= (currentSlideDurationMs / 2UL));
    for (int k = 0; k < 8 && k < (int)idx.size(); k++) {
      const auto &nd = state.loraNodes[idx[k]];
      int cx = (k < 4) ? 0 : 56, cy = 25 + (k % 4) * 12;
      String nm = nd.shortName.length() > 0 ? nd.shortName : nd.id.substring(nd.id.length() > 4 ? nd.id.length() - 4 : 0);
      d->drawUTF8(cx, cy, nm.substring(0, 4).c_str());
      unsigned long ago = nd.lastSeen > 0 ? (millis() - nd.lastSeen) / 1000UL : (nd.lastSeenEpoch > 1700000000UL && time(nullptr) >= (time_t)nd.lastSeenEpoch ? (unsigned long)(time(nullptr) - nd.lastSeenEpoch) : 999999UL);
      bool online = (nd.lastSeen > 0 && ago <= 10800UL);
      if (showBars && online) {
        if (nd.rssi != 0 || nd.snr != 0.0f) {
          int bars = (nd.snr >= 5.0f && nd.rssi > -95) ? 4 : (nd.snr >= 0.0f ? 3 : (nd.snr >= -7.0f ? 2 : 1));
          for (int b = 0; b < 4; b++) { int bh = 3 + b * 2; if (b < bars) d->drawBox(cx + 36 + b * 4, cy - bh, 3, bh); else d->drawFrame(cx + 36 + b * 4, cy - bh, 3, bh); }
        } else if (nd.via == "BLE") {
          int bx = cx + 45, by = cy - 8;
          d->drawVLine(bx, by, 8); d->drawLine(bx, by, bx + 3, by + 2); d->drawLine(bx + 3, by + 2, bx - 2, by + 6);
          d->drawLine(bx, by + 7, bx + 3, by + 5); d->drawLine(bx + 3, by + 5, bx - 2, by + 2);
        } else if (nd.via == "IP") {
          int wx = cx + 43, wy = cy - 1;
          d->drawPixel(wx, wy); d->drawCircle(wx, wy, 4, U8G2_DRAW_UPPER_RIGHT); d->drawCircle(wx, wy, 7, U8G2_DRAW_UPPER_RIGHT);
        } else {
          int gx = cx + 46, gy = cy - 5;
          d->drawCircle(gx, gy, 4); d->drawHLine(gx - 4, gy, 9); d->drawVLine(gx, gy - 4, 9);
        }
      } else {
        String ag = (ago < 60) ? "<1м" : (ago < 3600 ? (String(ago / 60) + "м") : (ago < 86400 ? (String(ago / 3600) + "ч") : (String(ago / 86400) + "д")));
        d->drawUTF8(cx + 52 - d->getUTF8Width(ag.c_str()), cy, ag.c_str());
      }
    }
  } else if (tp == SLIDE_LORA_INFO) {
    d->setFont(u8g2_font_6x12_t_cyrillic);
    d->drawUTF8(0, 10, "LoRa");
    String tm = "|" + formatTimeHMBlink();
    d->drawUTF8(108 - d->getUTF8Width(tm.c_str()), 10, tm.c_str());
    d->drawHLine(0, 12, 108);
    int onC = 0, totC = (int)state.loraNodes.size();
    for (const auto &nd : state.loraNodes) if (nd.lastSeen > 0 && (millis() - nd.lastSeen) <= 10800000UL) onC++;
    String cntS = "@" + String(onC) + "/" + String(totC);
    d->drawUTF8(0, 23, cntS.c_str());
    const char* rNames[] = {"CLIENT","CL_MUTE","ROUTER","RTR_LATE","REPEATER","TRACKER","SENSOR","TAK","CL_HID","LOST","TAK_TRK","RTR_CL"};
    String rl = (cfg.loraRole <= 11) ? rNames[cfg.loraRole] : "CLIENT";
    d->drawUTF8(max(d->getUTF8Width(cntS.c_str()) + 3, 108 - d->getUTF8Width(rl.c_str())), 23, rl.c_str());
    d->setClipWindow(0, 25, 108, 37);
    String nm = String(cfg.nodeLongName) + " (" + String(cfg.nodeShortName) + ")";
    int nw = d->getUTF8Width(nm.c_str());
    if (nw <= 108) d->drawUTF8((108 - nw) / 2, 35, nm.c_str());
    else { int sh = ((millis() - lastSlideSwitchMs) / 45UL) % (nw + 18); d->drawUTF8(-sh, 35, nm.c_str()); d->drawUTF8(-sh + nw + 18, 35, nm.c_str()); }
    d->setMaxClipWindow();
    d->setClipWindow(0, 37, 108, 49);
    bool showFreq = (((millis() - lastSlideSwitchMs) / 3000UL) % 2 == 1);
    if (!showFreq) {
      String tpS = String(cfg.mqttTopic); tpS.replace("/#", ""); if (tpS.endsWith("/")) tpS.remove(tpS.length() - 1);
      tpS += "/" + String(cfg.loraChanName);
      int tw = d->getUTF8Width(tpS.c_str());
      if (tw <= 108) d->drawUTF8((108 - tw) / 2, 47, tpS.c_str());
      else { int sh = ((millis() - lastSlideSwitchMs) / 45UL) % (tw + 18); d->drawUTF8(-sh, 47, tpS.c_str()); d->drawUTF8(-sh + tw + 18, 47, tpS.c_str()); }
    } else {
      char frB[32]; snprintf(frB, sizeof(frB), "%.3f (S%u/H%u)", cfg.loraFreq + cfg.loraFreqOffset, cfg.loraChanNum, cfg.loraHopLimit);
      d->drawUTF8(max(0, (108 - d->getUTF8Width(frB)) / 2), 47, frB);
    }
    d->setMaxClipWindow();
    String pctS = String(state.loraAirUtilPct) + "%";
    int pw = d->getUTF8Width(pctS.c_str()), barW = 104 - pw;
    d->drawFrame(0, 52, barW, 10);
    int fillW = constrain((barW - 2) * state.loraAirUtilPct / 100, 0, barW - 2);
    if (fillW > 0) d->drawBox(1, 53, fillW, 8);
    d->drawUTF8(barW + 3, 61, pctS.c_str());
  }

 else if (tp == SLIDE_CHAT) {
    d->setFont(u8g2_font_6x12_t_cyrillic); d->drawUTF8(0, 11, "ЧАТ");
    bool showHint = state.unreadMeshMsg && (((millis() - lastSlideSwitchMs) / 3500UL) % 2 == 1);
    String rTag = showHint ? "|2xPRG=проч" : ("|" + formatTimeHMBlink());
    d->drawUTF8(106 - d->getUTF8Width(rTag.c_str()), 11, rTag.c_str());
    d->drawHLine(0, 14, 106);
    if (state.chatHistory.empty()) d->drawUTF8(0, 38, "Нет сообщений");
    else { const ChatMessage &m = state.chatHistory.back(); d->drawUTF8(0, 28, (m.timeStr + " " + m.sender).c_str()); d->drawUTF8(0, 46, m.text.substring(0, 17).c_str()); }
  }
  drawRightStatusBar(d);
}
void renderMatrixDissolveU8g2(U8G2* d, bool isOut, uint8_t variant, float rawP) {
  uint8_t pickEye = (variant == 0) ? mtxEye0 : mtxEye1;
  if ((!isOut && rawP < 0.30f) || (isOut && rawP > 0.72f)) {
    float zp = !isOut ? (rawP / 0.30f) : (1.0f - ((rawP - 0.72f) / 0.28f)); zp *= zp;
    float ex = ((pickEye == 0) ? 38.0f : 90.0f) + eyeCurX, ey = 32.0f + eyeCurY;
    float ox = ((pickEye == 0) ? 90.0f : 38.0f) + eyeCurX;
    int oh = max(2, (int)lroundf(eyeCurH));
    d->drawRBox((int)lroundf(ox) - 15, (int)lroundf(ey) - oh / 2, 30, oh, min(6, oh / 2));
    int cw = (int)lroundf(30.0f + 102.0f * zp), ch = max(2, (int)lroundf(eyeCurH + (66.0f - eyeCurH) * zp));
    int cr = min(6, min(cw, ch) / 2);
    d->drawRBox((int)lroundf(ex + (64.0f - ex) * zp) - cw / 2, (int)lroundf(ey + (32.0f - ey) * zp) - ch / 2, cw, ch, cr); return;
  }
  drawStaticContentU8g2(d, mtxTargetType, mtxTargetNode);
  uint8_t* buf = d->getBufferPtr(); static uint8_t snap[1024]; memcpy(snap, buf, 1024); memset(buf, 0, 1024); const char glyphs[] = "0179AZ#$%@*+";
  if (!isOut) {
    float mp = (rawP - 0.30f) / 0.70f;
    for (int col = 0; col < 25; col++) {
      int gx = col * 5 + 1, headY = (int)lroundf(mp * 82.0f) + (((col * 19) % 15) - 7);
      for (int y = 0; y < 64; y++) {
        int idx = (y >> 3) * 128;
        if (y > headY + 2) { for (int dx = 0; dx < 5; dx++) if (gx + dx < 128) buf[idx + gx + dx] |= (1 << (y & 7)); }
        else if (y <= headY - 12) { for (int dx = 0; dx < 5; dx++) { int x = gx + dx; if (x < 128 && (snap[idx + x] & (1 << (y & 7)))) buf[idx + x] |= (1 << (y & 7)); } }
      }
      d->setFont(u8g2_font_5x7_tr);
      for (int k = 0; k < 2; k++) { int gy = headY - k * 7; if (gy >= 0 && gy < 64) { char chStr[2] = { glyphs[(col + k + (millis() / 55)) % 12], 0 }; d->drawStr(gx, gy + 6, chStr); } }
    }
  } else {
    float op = rawP / 0.72f;
    for (int col = 0; col < 32; col++) {
      int gx = col * 4; float df = ((col * 13) % 10) * 0.025f, cp = constrain((op - df) / max(0.20f, 0.75f - df), 0.0f, 1.0f);
      int wTop = (int)lroundf(cp * 72.0f), dY = (int)lroundf(cp * cp * 48.0f);
      for (int y = 0; y < 64; y++) {
        if (y + dY < 64 && y + dY >= wTop) { int sI = (y >> 3) * 128, dI = ((y + dY) >> 3) * 128; for (int dx = 0; dx < 4; dx++) if (snap[sI + gx + dx] & (1 << (y & 7))) buf[dI + gx + dx] |= (1 << ((y + dY) & 7)); }
        if (y < wTop - 6) { int dI = (y >> 3) * 128; for (int dx = 0; dx < 4; dx++) buf[dI + gx + dx] |= (1 << (y & 7)); }
      }
      if (col % 2 == 0) { d->setFont(u8g2_font_5x7_tr); int gy1 = wTop - 6; if (gy1 >= 0 && gy1 < 64) { char c1[2] = { glyphs[(col + (millis() / 55)) % 12], 0 }; d->drawStr(gx, gy1 + 6, c1); } }
    }
  }
}
void drawDiagIcon(U8G2* d, int x, int y, int tp) {
  if (tp == 0) { d->drawPixel(x + 4, y + 8); d->drawHLine(x + 2, y + 6, 5); d->drawHLine(x + 1, y + 4, 7); }
  else if (tp == 1) { d->drawFrame(x + 3, y + 3, 3, 3); d->drawBox(x, y + 4, 2, 2); d->drawBox(x + 7, y + 4, 2, 2); }
  else if (tp == 2) { d->drawCircle(x + 4, y + 5, 4); d->drawVLine(x + 4, y + 3, 3); d->drawHLine(x + 4, y + 5, 2); }
  else if (tp == 3) { d->drawVLine(x + 4, y + 3, 6); d->drawLine(x + 2, y + 1, x + 6, y + 1); }
  else if (tp == 4) { d->drawVLine(x + 1, y + 2, 6); d->drawVLine(x + 7, y + 2, 6); d->drawLine(x + 1, y + 2, x + 4, y + 5); d->drawLine(x + 7, y + 2, x + 4, y + 5); }
  else if (tp == 5) { d->drawVLine(x + 4, y + 2, 5); d->drawDisc(x + 4, y + 7, 2); }
  else if (tp == 6) { d->drawFrame(x + 1, y + 2, 7, 5); d->drawHLine(x, y + 8, 9); }
  else { d->drawRFrame(x + 1, y + 2, 7, 6, 1); d->drawPixel(x + 3, y + 4); d->drawPixel(x + 5, y + 4); }
}
bool isRuHoliday(int m, int d) {
  return (m == 1 && d <= 8) || (m == 2 && d == 23) || (m == 3 && d == 8) || (m == 5 && (d == 1 || d == 9)) || (m == 6 && d == 12) || (m == 11 && d == 4);
}
void drawCalendarSlideU8g2(U8G2* d, bool blinkOn) {
  static uint8_t calCache[1024]; static int cMon = -1, cDay = -1, cYear = -1;
  time_t loc = getActiveLocalTime(); struct tm ti;
  if (loc > 0) gmtime_r(&loc, &ti); else { memset(&ti, 0, sizeof(ti)); ti.tm_mday = 2; ti.tm_mon = 11; ti.tm_year = 126; ti.tm_wday = 3; }
  int curD = ti.tm_mday, curM = ti.tm_mon + 1, curY = ti.tm_year + 1900;
  int dow1 = ((ti.tm_wday == 0 ? 6 : ti.tm_wday - 1) - ((curD - 1) % 7) + 7) % 7;
  int dim = (curM == 2) ? ((curY % 4 == 0 && (curY % 100 != 0 || curY % 400 == 0)) ? 29 : 28) : ((curM == 4 || curM == 6 || curM == 9 || curM == 11) ? 30 : 31);
  if (cMon != curM || cDay != curD || cYear != curY) {
    cMon = curM; cDay = curD; cYear = curY;
    const char* mNames[12] = {"ЯНВАРЬ","ФЕВРАЛЬ","МАРТ","АПРЕЛЬ","МАЙ","ИЮНЬ","ИЮЛЬ","АВГУСТ","СЕНТЯБРЬ","ОКТЯБРЬ","НОЯБРЬ","ДЕКАБРЬ"};
    const char* wNames[7]  = {"ПН","ВТ","СР","ЧТ","ПТ","СБ","ВС"};
    d->clearBuffer(); d->setFont(u8g2_font_5x7_t_cyrillic);
    String hdr = String(mNames[ti.tm_mon % 12]) + " " + String(curY);
    d->drawUTF8((110 - d->getUTF8Width(hdr.c_str())) / 2, 7, hdr.c_str()); d->drawHLine(0, 9, 110);
    for (int r = 0; r < 7; r++) {
      int y = 17 + r * 7;
      if (r >= 5) { d->drawBox(0, y - 6, 12, 7); d->setDrawColor(0); d->drawUTF8(1, y, wNames[r]); d->setDrawColor(1); } else d->drawUTF8(1, y, wNames[r]);
    }
    d->drawVLine(13, 10, 54);
    for (int day = 1; day <= dim; day++) {
      int idx = dow1 + day - 1, col = idx / 7, row = idx % 7, x = 15 + col * 16, y = 17 + row * 7;
      char db[4]; snprintf(db, sizeof(db), "%2d", day);
      if (row >= 5 || isRuHoliday(curM, day)) d->drawFrame(x - 1, y - 6, 13, 7);
      d->drawStr(x, y, db);
    }
    memcpy(calCache, d->getBufferPtr(), 1024);
  } else memcpy(d->getBufferPtr(), calCache, 1024);
  int idx = dow1 + curD - 1, x = 15 + (idx / 7) * 16, y = 17 + (idx % 7) * 7;
  d->setDrawColor(blinkOn ? 2 : 0); d->drawBox(x - 1, y - 6, 13, 7); d->setDrawColor(1);
  drawRightStatusBar(d);
}
void drawArcSeg(U8G2* d, float cx, float cy, float r, float a0, float a1) {
  for (int i = 0; i < 18; i++) {
    float t1 = a0 + (a1 - a0) * i / 18.0f, t2 = a0 + (a1 - a0) * (i + 1) / 18.0f;
    int x1 = (int)lroundf(cx + cosf(t1) * r), y1 = (int)lroundf(cy + sinf(t1) * r);
    int x2 = (int)lroundf(cx + cosf(t2) * r), y2 = (int)lroundf(cy + sinf(t2) * r);
    d->drawLine(x1, y1, x2, y2); d->drawLine(x1, y1 + 1, x2, y2 + 1);
  }
}
void renderTunnelToCalU8g2(U8G2* d, bool isOut, float rawP) {
  float p = isOut ? (1.0f - rawP) : rawP; const float PI_F = 3.1415926f;
  if (p < 0.22f) {
    float t = p / 0.22f, lx = 38.0f + eyeCurX * (1.0f - t), rx = 90.0f + eyeCurX * (1.0f - t), cy = 32.0f + eyeCurY * (1.0f - t) + 4.0f * t;
    if (t < 0.35f) { float bt = t / 0.35f; int h = max(2, (int)lroundf(eyeCurH + (2.0f - eyeCurH) * bt)); int r = min(2, h / 2); d->drawRBox((int)lx - 14, (int)cy - h / 2, 28, h, r); d->drawRBox((int)rx - 14, (int)cy - h / 2, 28, h, r); }
    else { float bt = (t - 0.35f) / 0.65f; bt = bt * bt * (3.0f - 2.0f * bt); for (int i = 0; i < 16; i++) { float u1 = -1.0f + 2.0f * i / 16.0f, u2 = -1.0f + 2.0f * (i + 1) / 16.0f; int dy1 = (int)lroundf(14.0f * bt * sqrtf(max(0.0f, 1.0f - u1 * u1))), dy2 = (int)lroundf(14.0f * bt * sqrtf(max(0.0f, 1.0f - u2 * u2))); d->drawLine((int)(lx + u1 * 14), (int)cy - dy1, (int)(lx + u2 * 14), (int)cy - dy2); d->drawLine((int)(rx + u1 * 14), (int)cy - dy1, (int)(rx + u2 * 14), (int)cy - dy2); } }
  } else if (p < 0.40f) {
    float t = (p - 0.22f) / 0.18f; t = t * t * (3.0f - 2.0f * t);
    drawArcSeg(d, 38.0f + 26.0f * t, 36.0f - 4.0f * t, 14.0f + 2.0f * t, -PI_F * (1.0f + 0.15f * t), -PI_F * 0.5f * t);
    drawArcSeg(d, 90.0f - 26.0f * t, 36.0f - 4.0f * t, 14.0f + 2.0f * t, -PI_F * (1.0f - 0.5f * t), PI_F * 0.15f * t);
  } else if (p < 0.56f) {
    float t = (p - 0.40f) / 0.16f; t = t * t * (3.0f - 2.0f * t);
    drawArcSeg(d, 64.0f, 32.0f, 16.0f, -PI_F * (1.15f + 0.35f * t), -PI_F * 0.5f);
    drawArcSeg(d, 64.0f, 32.0f, 16.0f, -PI_F * 0.5f, PI_F * (0.15f + 0.35f * t));
  } else {
    float t = (p - 0.56f) / 0.44f, outerR = 16.0f + t * t * 90.0f, openP = (t > 0.55f) ? ((t - 0.55f) / 0.45f) : 0.0f, damp = 1.0f - openP;
    int hx = 64 + (int)lroundf(sinf(t * 7.5f) * 14.0f * sinf(min(1.0f, t * 1.5f) * PI_F) * damp);
    int hy = 32 + (int)lroundf(cosf(t * 6.0f) * 8.0f * sinf(min(1.0f, t * 1.5f) * PI_F) * damp);
    int holeR = 16 + (int)lroundf(openP * openP * 64.0f);
    drawCalendarSlideU8g2(d, true); uint8_t* buf = d->getBufferPtr(); int hSq = holeR * holeR;
    for (int y = 0; y < 64; y++) { int dy2 = (y - hy) * (y - hy), idx = (y >> 3) * 128; for (int x = 0; x < 128; x++) if ((x - hx) * (x - hx) + dy2 > hSq) buf[idx + x] &= ~(1 << (y & 7)); }
    for (int k = 0; k < 6; k++) { float ph = fmodf(t * 2.8f + (float)k / 6.0f, 1.0f), rad = 16.0f + ph * ph * 78.0f; if (rad >= holeR && rad <= outerR) { float wf = (rad - 16.0f) / 78.0f; d->drawCircle(hx + (int)lroundf((64 - hx) * wf), hy + (int)lroundf((32 - hy) * wf), (int)lroundf(rad)); } }
  }
}

void renderChatTransU8g2(U8G2* d, bool isOut, float rawP) {
  static uint8_t chatCache[1024]; static int cCnt = -1; static uint32_t cTick = 0;
  uint32_t tk = millis() / 500UL;
  if (cCnt != (int)state.chatHistory.size() || cTick != tk) {
    cCnt = (int)state.chatHistory.size(); cTick = tk;
    d->clearBuffer(); drawStaticContentU8g2(d, SLIDE_CHAT, -1);
    memcpy(chatCache, d->getBufferPtr(), 1024);
  }
  d->clearBuffer(); uint8_t* buf = d->getBufferPtr();
  float p = isOut ? (1.0f - rawP) : rawP;
  auto drawRotRect = [&](float cx, float cy, float hw, float hh, float ang) {
    float c = cosf(ang), s = sinf(ang);
    float px[4] = {-hw, hw, hw, -hw}, py[4] = {-hh, -hh, hh, hh};
    int vx[4], vy[4];
    for (int i = 0; i < 4; i++) {
      vx[i] = (int)lroundf(cx + px[i] * c - py[i] * s);
      vy[i] = (int)lroundf(cy + px[i] * s + py[i] * c);
    }
    d->drawTriangle(vx[0], vy[0], vx[1], vy[1], vx[2], vy[2]);
    d->drawTriangle(vx[0], vy[0], vx[2], vy[2], vx[3], vy[3]);
  };

  auto drawSpark = [&](int sx, int sy, float life) {
    if ((unsigned)sx < 128 && (unsigned)sy < 64) {
      d->drawPixel(sx, sy);
      if (life > 0.3f && (unsigned)(sx + 1) < 128) d->drawPixel(sx + 1, sy);
    }
  };
  if (p >= 0.25f) {
    int thr = (int)lroundf(constrain((p - 0.32f) / 0.68f, 0.0f, 1.0f) * 256.0f);
    for (int y = 0; y < 64; y++) {
      int rIdx = (y >> 3) * 128; uint8_t bit = 1 << (y & 7);
      for (int x = 0; x < 128; x++)
        if ((chatCache[rIdx + x] & bit) && (((x * 73 + y * 151 + (x ^ y) * 29) & 255) < thr)) buf[rIdx + x] |= bit;
    }
  }
  if (!isSleepZzzMode) {
    float hw = 15.0f, hh = max(1.5f, eyeCurH * 0.5f);
    if (p < 0.25f) {
      float t = p / 0.25f, e = t * t * (3.0f - 2.0f * t);
      drawRotRect((38.0f + eyeCurX) * (1.0f - e) + (64.0f - hw) * e, (32.0f + eyeCurY) * (1.0f - e) + 32.0f * e, hw, hh, e * 6.28f);
      drawRotRect((90.0f + eyeCurX) * (1.0f - e) + (64.0f + hw) * e, (32.0f + eyeCurY) * (1.0f - e) + 32.0f * e, hw, hh, -e * 6.28f);
    } else {
      float st = (p - 0.25f) / 0.75f, sc = max(0.0f, 1.0f - st * 1.15f);
      if (sc > 0.05f) {
        drawRotRect(64.0f - hw * sc, 32.0f, hw * sc, hh * sc, 6.28f + st * 28.0f);
        drawRotRect(64.0f + hw * sc, 32.0f, hw * sc, hh * sc, -6.28f - st * 28.0f);
      }
      int cnt = (st < 0.85f) ? 28 : (int)lroundf(28.0f * (1.0f - st) / 0.15f);
      for (int k = 0; k < cnt; k++) {
        float lf = fmodf(st * 3.5f + k * 0.17f, 1.0f);
        float a = ((k % 3 == 0) ? -1.57f : ((k % 3 == 1) ? 1.57f : (k * 0.9f))) + (((k * 37) % 100) - 50) * 0.02f;
        float dist = lf * (22.0f + (k % 5) * 9.0f);
        drawSpark(64 + (int)lroundf(cosf(a) * dist * 1.5f), 32 + (int)lroundf(sinf(a) * dist), lf);
      }
    }
  } else {
    d->setFont(u8g2_font_5x7_tr);
    if (p < 0.25f) {
      float t = p / 0.25f, e = t * t * (3.0f - 2.0f * t);
      drawRotRect(38.0f + 9.0f * e, 36.0f, 15.0f, 1.5f, e * 14.0f);
      drawRotRect(90.0f - 9.0f * e, 36.0f, 15.0f, 1.5f, -e * 14.0f);
      int zx = (int)lroundf(96.0f - 40.0f * e), zy = (int)lroundf(26.0f + 8.0f * e);
      d->drawStr(zx, zy, "z"); d->drawStr(zx + 6, zy - 6, "z"); d->drawStr(zx + 12, zy - 12, "Z");
    } else {
      float st = (p - 0.25f) / 0.75f;
      drawRotRect(47.0f, 36.0f, 15.0f, 1.5f, 14.0f + st * 42.0f);
      drawRotRect(81.0f, 36.0f, 15.0f, 1.5f, -14.0f - st * 42.0f);
      int topY = 20 + (int)lroundf(st * 28.0f);
      if (topY < 46) {
        d->setClipWindow(54, topY, 76, 48);
        d->drawStr(56, 44, "z"); d->drawStr(61, 38, "z"); d->drawStr(66, 32, "Z");
        d->setMaxClipWindow();
      }
      int cnt = (st < 0.88f) ? 32 : (int)lroundf(32.0f * (1.0f - st) / 0.12f);
      for (int k = 0; k < cnt; k++) {
        float lf = fmodf(st * 3.8f + k * 0.19f, 1.0f);
        if (k % 2 == 0) {
          float a = 1.57f + (((k * 41) % 100) - 50) * 0.024f;
          float dist = lf * (18.0f + (k % 4) * 7.0f);
          drawSpark(64 + (int)lroundf(cosf(a) * dist * 1.4f), min(62, topY + 12) + (int)lroundf(sinf(a) * dist), lf);
        } else {
          float bx = (k % 4 == 1) ? 47.0f : 81.0f;
          float a = k * 1.37f + st * 12.0f, rad = 14.0f + lf * 16.0f;
          drawSpark((int)lroundf(bx + cosf(a) * rad), (int)lroundf(36.0f + sinf(a) * rad), lf);
        }
      }
    }
  }
}

void drawLauncherU8g2(U8G2* d) {
  d->clearBuffer();
  String titles[9] = {
    "Радио:" + String(cfg.radio24Mode == 0 ? "WiFi" : (cfg.radio24Mode == 1 ? "BLE" : "ОТКЛ")),
    "Таймер:" + String(state.timerRunning ? "ВКЛ" : "ОТКЛ"),
    "Будил:" + String(cfg.alarmEnabled ? "ВКЛ" : "ОТКЛ"),
    "Дата/Время",
    "Ярк:" + String((cfg.internalOledBrightness * 100) / 255) + "%",
    "Инверс:" + String(cfg.invertDisplay ? "ВКЛ" : "ОТКЛ"),
    "Режим:" + String(cfg.manualCarousel ? "Ручн" : "Авто"),
    "Джарвис ИИ",
    "Реле 1:" + String(state.relay1State ? "ВКЛ" : "ОТКЛ")
  };
  const char* tags[9] = { "2.4G", "TMR", "ALM", "CLK", "BRT", "INV", "A/P", "AI", "REL" };
  d->setFont(u8g2_font_6x12_t_cyrillic);
  String tm = "|" + formatTimeHMBlink();
  int tmW = d->getUTF8Width(tm.c_str()), winW = 126 - tmW;
  d->drawUTF8(128 - tmW, 11, tm.c_str());
  d->setClipWindow(0, 0, winW, 13);
  int tw = d->getUTF8Width(titles[state.launcherIdx].c_str());
  if (tw <= winW) d->drawUTF8(2, 11, titles[state.launcherIdx].c_str());
  else { int sh = ((millis() - state.launcherLastActMs) / 45UL) % (tw + 14); d->drawUTF8(2 - sh, 11, titles[state.launcherIdx].c_str()); d->drawUTF8(2 - sh + tw + 14, 11, titles[state.launcherIdx].c_str()); }
  d->setMaxClipWindow();
  d->drawHLine(0, 13, 128);
  for (uint8_t i = 0; i < 9; i++) {
    int col = i % 3, row = i / 3;
    int x = 1 + col * 42, y = 16 + row * 16;
    if (i == state.launcherIdx) {
      d->drawRBox(x, y, 40, 14, 2); d->setDrawColor(0);
    } else {
      d->drawRFrame(x, y, 40, 14, 2);
    }
    d->setFont(u8g2_font_5x7_tr);
    d->drawStr(x + (40 - d->getStrWidth(tags[i])) / 2, y + 10, tags[i]);
    d->setDrawColor(1);
  }
}

void drawRotDiamond(U8G2* d, float cx, float cy, float rx, float ry, float ang) {
  float c = cosf(ang), s = sinf(ang);
  float px[4] = {0, rx, 0, -rx}, py[4] = {-ry, 0, ry, 0};
  int vx[4], vy[4];
  for (int i = 0; i < 4; i++) { vx[i] = (int)lroundf(cx + px[i] * c - py[i] * s); vy[i] = (int)lroundf(cy + px[i] * s + py[i] * c); }
  for (int i = 0; i < 4; i++) { int n = (i + 1) & 3; d->drawLine(vx[i], vy[i], vx[n], vy[n]); }
}

void renderLauncherPortalU8g2(U8G2* d, bool isOut, float rawP) {
  float p = isOut ? (1.0f - rawP) : rawP;
  auto drawThickSeg = [&](int x1, int y1, int x2, int y2) {
    d->drawLine(x1, y1, x2, y2); d->drawLine(x1, y1 + 1, x2, y2 + 1);
  };
  auto drawClippedLine = [&](int x0, int y0, int x1, int y1) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
      if ((unsigned)x0 < 128U && (unsigned)y0 < 64U) d->drawPixel(x0, y0);
      if (x0 == x1 && y0 == y1) break;
      int e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  };
  auto drawSq1x1 = [&](float cx, float cy, float h, float ang) {
    float c = cosf(ang), s = sinf(ang);
    float px[4] = {-h, h, h, -h}, py[4] = {-h, -h, h, h};
    int vx[4], vy[4];
    for (int i = 0; i < 4; i++) { vx[i] = (int)lroundf(cx + px[i] * c - py[i] * s); vy[i] = (int)lroundf(cy + px[i] * s + py[i] * c); }
    for (int i = 0; i < 4; i++) { int n = (i + 1) & 3; drawClippedLine(vx[i], vy[i], vx[n], vy[n]); }
  };

  if (p < 0.22f) {
    float t = p / 0.22f; int cy = (int)lroundf(32.0f + 4.0f * t);
    if (t < 0.35f) {
      int h = max(2, (int)lroundf(26.0f * (1.0f - t / 0.35f)));
      d->drawRBox(24, cy - h / 2, 28, h, 1); d->drawRBox(76, cy - h / 2, 28, h, 1);
    } else {
      int dy = (int)lroundf(14.0f * ((t - 0.35f) / 0.65f));
      drawThickSeg(24, cy, 38, cy - dy); drawThickSeg(38, cy - dy, 52, cy);
      drawThickSeg(76, cy, 90, cy - dy); drawThickSeg(90, cy - dy, 104, cy);
    }
  } else if (p < 0.50f) {
    float t = (p - 0.22f) / 0.28f;
    if (t < 0.55f) {
      float st = t / 0.55f; int lx = (int)lroundf(38.0f + 12.0f * st), rx = (int)lroundf(90.0f - 12.0f * st);
      drawThickSeg(lx - 14, 36, lx, 22); drawThickSeg(lx, 22, lx + 14, 36);
      drawThickSeg(rx - 14, 36, rx, 22); drawThickSeg(rx, 22, rx + 14, 36);
    } else {
      float st = (t - 0.55f) / 0.45f;
      int yTop = (int)lroundf(36.0f - 18.0f * st), ySide = (int)lroundf(22.0f + 10.0f * st);
      int xBot = (int)lroundf(36.0f + 28.0f * st), yBot = (int)lroundf(36.0f + 10.0f * st);
      drawThickSeg(64, yTop, 50, ySide); drawThickSeg(50, ySide, xBot, yBot);
      drawThickSeg(64, yTop, 78, ySide); drawThickSeg(78, ySide, 128 - xBot, yBot);
    }
  } else {
    float t = (p - 0.50f) / 0.50f;
    const float initH[4] = {9.9f, 7.0f, 4.95f, 3.5f};
    const float initAng[4] = {0.785398f, 0.0f, 0.785398f, 0.0f};
    float zoom = powf(34.0f / initH[3], t);
    float inRatio = min(1.0f, logf(zoom) / logf(32.0f / initH[3]));
    float inH = initH[3] * zoom;
    float inAng = initAng[3] + inRatio * 6.283185f;
    drawLauncherU8g2(d);
    if (inH <= 33.5f) {
      uint8_t* buf = d->getBufferPtr();
      static uint8_t snap[1024]; memcpy(snap, buf, 1024); memset(buf, 0, 1024);
      float ca = cosf(inAng), sa = sinf(inAng);
      float visH = min(32.0f, inH);
      float imgSc = max(0.12f, visH / 32.0f);
      float openFull = (inRatio > 0.85f) ? ((inRatio - 0.85f) / 0.15f) : 0.0f;
      float clipHW = visH + (64.0f - visH) * openFull;
      for (int y = 0; y < 64; y++) {
        float dy = (float)y - 32.0f; uint8_t dMask = (uint8_t)(1U << (y & 7)); int dRow = (y >> 3) * 128;
        for (int x = 0; x < 128; x++) {
          float dx = (float)x - 64.0f;
          if (fabsf(dx * ca + dy * sa) <= clipHW && fabsf(-dx * sa + dy * ca) <= visH) {
            int sx = (int)lroundf(64.0f + dx / imgSc), sy = (int)lroundf(32.0f + dy / imgSc);
            if ((unsigned)sx < 128U && (unsigned)sy < 64U) {
              if (snap[(sy >> 3) * 128 + sx] & (uint8_t)(1U << (sy & 7))) buf[dRow + x] |= dMask;
            }
          }
        }
      }
      for (int i = 0; i < 4; i++) {
        float curH = initH[i] * zoom;
        if (curH > 33.5f) continue;
        float rEdge = min(1.0f, logf(zoom) / logf(32.0f / initH[i]));
        float turns = (i % 2 == 0) ? 0.75f : 1.0f;
        float curAng = initAng[i] + rEdge * 3.1415926f * turns;
        if (curH >= 31.8f) drawSq1x1(64.0f, 31.5f, 31.5f, curAng);
        else drawSq1x1(64.0f, 32.0f, curH, curAng);
      }
    }
  }
}

void drawIcon16x16U8g2(U8G2* d, int x, int y, int id) {
  if (id == 0) { // LoRa (<L>)
    d->drawVLine(x + 7, y + 4, 8); d->drawHLine(x + 7, y + 11, 4);
    d->drawVLine(x + 4, y + 5, 6); d->drawVLine(x + 2, y + 3, 10);
    d->drawVLine(x + 12, y + 5, 6); d->drawVLine(x + 14, y + 3, 10);
  } else if (id == 1) { // 2.4G: BLE или Wi-Fi (<W>)
    if (cfg.radio24Mode == 1) {
      d->drawVLine(x + 8, y + 2, 12); d->drawLine(x + 8, y + 2, x + 12, y + 5); d->drawLine(x + 12, y + 5, x + 4, y + 11);
      d->drawLine(x + 8, y + 13, x + 12, y + 10); d->drawLine(x + 12, y + 10, x + 4, y + 5);
    } else {
      d->drawLine(x + 5, y + 5, x + 6, y + 11); d->drawLine(x + 6, y + 11, x + 8, y + 7); d->drawLine(x + 8, y + 7, x + 10, y + 11); d->drawLine(x + 10, y + 11, x + 11, y + 5);
      d->drawVLine(x + 3, y + 5, 6); d->drawVLine(x + 1, y + 3, 10);
      d->drawVLine(x + 13, y + 5, 6); d->drawVLine(x + 15, y + 3, 10);
    }
  } else if (id == 2) { // MQTT (м>))
    d->drawVLine(x + 1, y + 9, 6); d->drawVLine(x + 5, y + 9, 6); d->drawLine(x + 1, y + 9, x + 3, y + 12); d->drawLine(x + 5, y + 9, x + 3, y + 12);
    d->drawCircle(x + 7, y + 9, 5, U8G2_DRAW_UPPER_RIGHT); d->drawCircle(x + 7, y + 9, 8, U8G2_DRAW_UPPER_RIGHT);
  } else if (id == 3) { // GPS (Наклонная тарелка без лишней дуги)
    d->drawCircle(x + 9, y + 5, 8, U8G2_DRAW_LOWER_LEFT);
    d->drawHLine(x + 8, y + 13, 6); d->drawPixel(x + 7, y + 12); d->drawPixel(x + 13, y + 12);
    d->drawLine(x + 2, y + 5, x + 12, y + 11);
    d->drawLine(x + 8, y + 8, x + 12, y + 4);
  } else if (id == 4) { // АКБ / Молния
    d->drawFrame(x + 2, y + 4, 11, 8); d->drawBox(x + 13, y + 6, 2, 4);
    d->drawLine(x + 8, y + 5, x + 5, y + 8); d->drawHLine(x + 5, y + 8, 5); d->drawLine(x + 9, y + 8, x + 6, y + 11);
  } else if (id == 5) { // NTP Глобус
    d->drawCircle(x + 8, y + 8, 6); d->drawHLine(x + 2, y + 8, 13); d->drawVLine(x + 8, y + 2, 13); d->drawEllipse(x + 8, y + 8, 3, 6);
  } else if (id == 6) { // ИскИн Джарвис
    d->drawRFrame(x + 2, y + 4, 12, 8, 2); d->drawBox(x + 5, y + 7, 2, 2); d->drawBox(x + 9, y + 7, 2, 2);
  } else if (id == 7) { // Звук I2S
    d->drawBox(x + 3, y + 6, 3, 4); d->drawTriangle(x + 6, y + 6, x + 9, y + 3, x + 9, y + 12);
    d->drawCircle(x + 10, y + 8, 3, U8G2_DRAW_UPPER_RIGHT | U8G2_DRAW_LOWER_RIGHT);
  } else if (id == 8) { // Будильник
    d->drawCircle(x + 8, y + 9, 5); d->drawVLine(x + 8, y + 6, 3); d->drawHLine(x + 8, y + 9, 2);
    d->drawLine(x + 2, y + 4, x + 5, y + 2); d->drawLine(x + 14, y + 4, x + 11, y + 2);
  } else if (id == 9) { // Таймер
    d->drawHLine(x + 4, y + 2, 9); d->drawHLine(x + 4, y + 13, 9); d->drawLine(x + 4, y + 2, x + 12, y + 13); d->drawLine(x + 12, y + 2, x + 4, y + 13);
    } else if (id == 10) { // Метео (градусник со шкалой)
    d->drawRFrame(x + 6, y + 2, 4, 9, 1); d->drawDisc(x + 8, y + 12, 2); d->drawHLine(x + 11, y + 4, 2); d->drawHLine(x + 11, y + 7, 2);
  } else if (id == 12) { // Маскот с крестиками (Я не в норме)
    d->drawRFrame(x + 2, y + 4, 12, 8, 2);
    d->drawLine(x + 4, y + 6, x + 6, y + 9); d->drawLine(x + 6, y + 6, x + 4, y + 9);
    d->drawLine(x + 9, y + 6, x + 11, y + 9); d->drawLine(x + 11, y + 6, x + 9, y + 9);
  } else if (id == 13) { // Конверт (Новое сообщение)
    d->drawFrame(x + 2, y + 4, 12, 8); d->drawLine(x + 2, y + 4, x + 8, y + 9); d->drawLine(x + 13, y + 4, x + 8, y + 9);
  } else if (id == 14) { // ПК / Монитор (Мы в норме / Шлюз ПК)
    d->drawFrame(x + 2, y + 3, 12, 8); d->drawHLine(x + 1, y + 13, 14);
  } else { // Реле (радиотехнический выключатель —o/ o—)
    d->drawHLine(x + 1, y + 10, 4); d->drawCircle(x + 6, y + 10, 1); d->drawLine(x + 7, y + 9, x + 11, y + 5);
    d->drawCircle(x + 11, y + 10, 1); d->drawHLine(x + 12, y + 10, 3);
  }
}

void drawMatrix3x4U8g2(U8G2* d) {
  bool act[12] = {
    (cfg.loraEnabled && state.loraDebug.indexOf("OK") >= 0),
    (cfg.radio24Mode == 1 || WiFi.status() == WL_CONNECTED),
    state.mqttConnected, state.gpsHasFix,
    (state.batCharging || state.batPct >= 0),
    state.netTimeSynced,
    (state.pcOnline && state.runtimeAiName.length() > 0),
    (cfg.i2sBclkPin > 0 && cfg.i2sBclkPin != 255),
    cfg.alarmEnabled, state.timerRunning,
    !isnan(state.homeTemp), (state.relay1State || state.relay2State)
  };
  String stTxt = "СИСТЕМА: " + String(act[0] && act[1] ? "ОК" : "РАБОТА") + (state.batPct >= 0 ? (" АКБ " + String(state.batPct) + "%") : "");
  String tm = "|" + formatTimeHMBlink();
  d->setFont(u8g2_font_5x7_t_cyrillic); int tmW = d->getUTF8Width(tm.c_str()), winW = 126 - tmW;
  d->drawUTF8(128 - tmW, 8, tm.c_str()); d->setClipWindow(0, 0, winW, 10);
  int tw = d->getUTF8Width(stTxt.c_str());
  if (tw <= winW) d->drawUTF8(1, 8, stTxt.c_str());
  else { int sh = ((millis() - lastSlideSwitchMs) / 45UL) % (tw + 16); d->drawUTF8(1 - sh, 8, stTxt.c_str()); d->drawUTF8(1 - sh + tw + 16, 8, stTxt.c_str()); }
  d->setMaxClipWindow();
  d->drawHLine(0, 10, 128);
  for (int i = 0; i < 12; i++) {
    int col = i % 4, row = i / 4, x = 14 + col * 28, y = 13 + row * 17;
    if (act[i]) { d->drawRBox(x, y, 16, 16, 2); d->setDrawColor(0); }
    else { d->drawRFrame(x, y, 16, 16, 2); }
    drawIcon16x16U8g2(d, x, y, i);
    d->setDrawColor(1);
  }
}

String fmtAnalogSlot(uint8_t fmt, const struct tm &ti) {
  const char* mRu[12] = {"ЯНВ","ФЕВ","МАР","АПР","МАЙ","ИЮН","ИЮЛ","АВГ","СЕН","ОКТ","НОЯ","ДЕК"};
  const char* dRu[7]  = {"ВС","ПН","ВТ","СР","ЧТ","ПТ","СБ"};
  char b[20] = {0};
  if (fmt == 1) snprintf(b, sizeof(b), "%02d.%02d.%02d|%s", ti.tm_mday, ti.tm_mon + 1, (ti.tm_year + 1900) % 100, dRu[ti.tm_wday % 7]);
  else if (fmt == 2) snprintf(b, sizeof(b), "%s'%02d", mRu[ti.tm_mon % 12], (ti.tm_year + 1900) % 100);
  else if (fmt == 3) snprintf(b, sizeof(b), "%02d|%s", ti.tm_mday, dRu[ti.tm_wday % 7]);
  else if (fmt == 4) snprintf(b, sizeof(b), "%s|%02d", dRu[ti.tm_wday % 7], ti.tm_mday);
  else if (fmt == 5) snprintf(b, sizeof(b), "%s", mRu[ti.tm_mon % 12]);
  else if (fmt == 6) snprintf(b, sizeof(b), "%04d", ti.tm_year + 1900);
  else if (fmt == 7) snprintf(b, sizeof(b), "%02d", ti.tm_mday);
  else if (fmt == 8) snprintf(b, sizeof(b), "%s", dRu[ti.tm_wday % 7]);
  else if (fmt == 9) return fmtTemp(!isnan(state.netTemp) ? state.netTemp : state.homeTemp);
  else if (fmt == 10) return fmtTemp(state.homeTemp) + "/" + fmtTemp(state.netTemp);
  else if (fmt == 11) return (state.batPct >= 0) ? (String(state.batPct) + "%") : "USB";
  return String(b);
}

void drawAnalogClockU8g2(U8G2* d) {
  int cx = 64, cy = 32, r = 30;
  if (cfg.analogShape == 1) d->drawFrame(cx - r, cy - r, r * 2, r * 2);
  else d->drawCircle(cx, cy, r);
  for (int i = 0; i < 12; i++) {
    float a = i * 0.523599f;
    int x1 = cx + (int)lroundf(sinf(a) * (r - 3)), y1 = cy - (int)lroundf(cosf(a) * (r - 3));
    int x2 = cx + (int)lroundf(sinf(a) * r), y2 = cy - (int)lroundf(cosf(a) * r);
    if (i % 3 != 0) d->drawLine(x1, y1, x2, y2);
  }
  d->setFont(u8g2_font_6x10_tf);
  d->drawStr(cx - 5, cy - r + 9, "12"); d->drawStr(cx - 2, cy + r - 2, "6");
  d->drawStr(cx + r - 7, cy + 3, "3"); d->drawStr(cx - r + 3, cy + 3, "9");
  time_t loc = getActiveLocalTime(); struct tm ti;
  if (loc > 0) gmtime_r(&loc, &ti); else { memset(&ti, 0, sizeof(ti)); ti.tm_hour = 10; ti.tm_min = 10; ti.tm_mday = 15; ti.tm_mon = 11; ti.tm_year = 126; ti.tm_wday = 2; }
  float ha = ((ti.tm_hour % 12) + ti.tm_min / 60.0f) * 0.523599f, ma = (ti.tm_min + ti.tm_sec / 60.0f) * 0.10472f;
  int hx = cx + (int)lroundf(sinf(ha) * 16.0f), hy = cy - (int)lroundf(cosf(ha) * 16.0f);
  int mx = cx + (int)lroundf(sinf(ma) * 24.0f), my = cy - (int)lroundf(cosf(ma) * 24.0f);
  d->drawLine(cx, cy, hx, hy); d->drawLine(cx + 1, cy, hx + 1, hy); d->drawLine(cx, cy + 1, hx, hy + 1);
  d->drawLine(cx, cy, mx, my);
  bool eyesBlink = (eyeBlinkPhase > 0 && (int)eyeCurH < 6);
  d->setFont(u8g2_font_5x7_t_cyrillic);
  auto drawSlotBox = [&](int bx, int by, const String &txt, bool canBlink) {
    if (txt.length() == 0) return;
    int bw = min(126, (int)d->getUTF8Width(txt.c_str()) + 4);
    int x0 = constrain(bx - bw / 2, 1, 127 - bw);
    if (canBlink && eyesBlink) { d->drawHLine(x0, by, bw); return; }
    d->setClipWindow(0, 0, 128, 64);
    d->setDrawColor(0); d->drawBox(x0, by - 4, bw, 9); d->setDrawColor(1);
    d->drawFrame(x0, by - 4, bw, 9); d->drawUTF8(x0 + 2, by + 3, txt.c_str());
    d->setMaxClipWindow();
  };

  drawSlotBox(cx, cy - 14, fmtAnalogSlot(cfg.analogTopFmt, ti), false);
  drawSlotBox(cx, cy + 14, fmtAnalogSlot(cfg.analogBotFmt, ti), false);
  int xL = (cfg.analogBoxPos == 1) ? 16 : (cx - 17), xR = (cfg.analogBoxPos == 1) ? 112 : (cx + 17);
  drawSlotBox(xL, cy, fmtAnalogSlot(cfg.analogLeftFmt, ti), true);
  drawSlotBox(xR, cy, fmtAnalogSlot(cfg.analogRightFmt, ti), true);
  d->setDrawColor(0); d->drawDisc(cx, cy, 4);
  d->setDrawColor(1); d->drawCircle(cx, cy, 5);
  if ((millis() / 500UL) % 2 == 0) d->drawDisc(cx, cy, 1);
}

void drawMapOrRadarU8g2(U8G2* d, bool isRadar) {
  d->setFont(u8g2_font_5x7_t_cyrillic);
  float hdRad = state.headingValid ? (-state.curHeadingDeg * 0.0174533f) : 0.0f;
  float cosH = cosf(hdRad), sinH = sinf(hdRad);
  float scM = isRadar ? (float)max((uint16_t)100, cfg.radarScaleM) : ((cfg.mapSnapScaleM > 50) ? (float)cfg.mapSnapScaleM : (float)max((uint16_t)100, cfg.radarScaleM));
  String scStr = (scM >= 1000.0f) ? (String((int)(scM / 1000.0f)) + "км") : (String((int)scM) + "м");
  String hdrLeft = isRadar ? ("РАДАР " + scStr) : String("КАРТА");
  String tm = "|" + formatTimeHMBlink();
  d->drawUTF8(1, 7, hdrLeft.c_str());
  d->drawUTF8(128 - d->getUTF8Width(tm.c_str()), 7, tm.c_str());
  char coordBuf[40]; snprintf(coordBuf, sizeof(coordBuf), "%s:%.5f|%.5f", state.gpsHasFix ? "GPS" : "РУЧН", state.curLat, state.curLon);
  d->drawUTF8(1, 63, coordBuf);
  if (!isRadar) {
    d->drawFrame(0, 9, 128, 46);
    static uint8_t mapMono[682]; static bool mapLoaded = false; static unsigned long lastMapChk = 0;
    if (!mapLoaded || millis() - lastMapChk > 1500UL) {
      lastMapChk = millis();
      fs::FS* fs = getFlashFs();
      if (fs && fs->exists("/maps/tile.bin")) {
        File mf = fs->open("/maps/tile.bin", FILE_READ);
        if (mf && mf.size() >= 682) { mf.read(mapMono, 682); mapLoaded = true; }
        if (mf) mf.close();
      }
    }

    if (mapLoaded) {
      for (int y = 0; y < 44; y++) for (int x = 0; x < 124; x++) {
        int bitIdx = y * 124 + x;
        if (mapMono[bitIdx >> 3] & (1 << (bitIdx & 7))) d->drawPixel(2 + x, 10 + y);
      }
    }
    int cx = 64, cy = 32;
    for (const auto &n : state.loraNodes) {
      if (n.isImported || (fabs(n.lat) < 0.1 && fabs(n.lon) < 0.1)) continue;
      float dyM = (float)((n.lat - state.curLat) * 111320.0), dxM = (float)((n.lon - state.curLon) * 111320.0 * cos(state.curLat * 0.0174533));
      float rx = dxM * cosH - dyM * sinH, ry = dxM * sinH + dyM * cosH;
      int px = cx + (int)lroundf((rx / scM) * 56.0f), py = cy - (int)lroundf((ry / scM) * 20.0f);
      if (px > 3 && px < 123 && py > 11 && py < 52) {
        d->drawBox(px - 2, py - 2, 5, 5);
        d->setDrawColor(0); d->drawBox(px - 1, py - 1, 3, 3);
        d->setDrawColor(1); d->drawPixel(px, py);
      }
    }
    d->setDrawColor(0); d->drawBox(cx - 5, cy - 1, 11, 3); d->drawBox(cx - 1, cy - 5, 3, 11);
    d->setDrawColor(1); d->drawHLine(cx - 4, cy, 9); d->drawVLine(cx, cy - 4, 9);
  } else {
    int cx = 64, cy = 32, r = 20;
    d->drawCircle(cx, cy, r); d->drawCircle(cx, cy, r / 2);
    d->drawHLine(cx - 3, cy, 7); d->drawVLine(cx, cy - 3, 7);
    // 24 градусные точки-деления снаружи крайнего круга (каждые 15°), вписанные в границы экрана
    for (int deg = 0; deg < 360; deg += 15) {
      float a = hdRad + deg * 0.0174533f;
      int tx = cx + (int)lroundf(sinf(a) * (r + 3));
      int ty = cy - (int)lroundf(cosf(a) * (r + 3));
      if (tx >= 1 && tx <= 126 && ty >= 9 && ty <= 54) d->drawPixel(tx, ty);
    }
    // Стороны света С В Ю З на внешнем круге (при отсутствии движения Север строго сверху)
    const char* dirs[4] = {"С", "В", "Ю", "З"};
    for (int i = 0; i < 4; i++) {
      float a = hdRad + i * 1.570796f;
      int lx = cx + (int)lroundf(sinf(a) * r) - 2;
      int ly = cy - (int)lroundf(cosf(a) * r) + 3;
      d->setDrawColor(0); d->drawBox(lx - 1, ly - 6, 7, 7);
      d->setDrawColor(1); d->drawUTF8(lx, ly, dirs[i]);
    }
    // Ноды без текстовых подписей: 1px чёрный ореол, для избранных (isFavorite) +1px белый ореол
    for (const auto &n : state.loraNodes) {
      if (fabs(n.lat) < 0.1 && fabs(n.lon) < 0.1) continue;
      if (cfg.radarFilter == 1 && n.via != "LoRa") continue;
      if (cfg.radarFilter == 2 && !state.gpsHasFix) continue;
      float dyM = (float)((n.lat - state.curLat) * 111320.0);
      float dxM = (float)((n.lon - state.curLon) * 111320.0 * cos(state.curLat * 0.0174533));
      float rx = dxM * cosH - dyM * sinH, ry = dxM * sinH + dyM * cosH;
      float dist = sqrtf(rx * rx + ry * ry), rr = min((float)r, (dist / scM) * (float)r);
      float ang = atan2f(rx, ry);
      int px = cx + (int)lroundf(sinf(ang) * rr), py = cy - (int)lroundf(cosf(ang) * rr);
      if (n.isFavorite) {
        d->setDrawColor(1); d->drawCircle(px, py, 4);
      }
      d->setDrawColor(0); d->drawDisc(px, py, 3);
      d->setDrawColor(1); d->drawDisc(px, py, 2);
    }
  }
}

void drawCleanBootU8g2(U8G2* d) {
  d->clearBuffer();
  d->setFont(u8g2_font_6x12_t_cyrillic);
  d->drawUTF8(0, 10, "Чистый старт");
  String tm = "|" + formatTimeHMBlink();
  d->drawUTF8(128 - d->getUTF8Width(tm.c_str()), 10, tm.c_str());
  d->drawHLine(0, 12, 128);
  bool isBle = (cfg.radio24Mode == 1);
  String wfNm = "Mesh_Setup_" + String(cfg.nodeShortName);
  d->drawUTF8(0, 23, (String(!isBle ? ">[●] " : " [ ] ") + "Wi-Fi: " + wfNm).c_str());
  d->setFont(u8g2_font_5x7_t_cyrillic);
  d->drawUTF8(18, 31, "IP: 192.168.4.1 (без пароля)");
  uint64_t m = ESP.getEfuseMac();
  char mb[24]; snprintf(mb, sizeof(mb), "%02X:%02X:%02X:%02X:%02X:%02X", (uint8_t)m, (uint8_t)(m>>8), (uint8_t)(m>>16), (uint8_t)(m>>24), (uint8_t)(m>>32), (uint8_t)(m>>40));
  d->drawUTF8(0, 40, (String(isBle ? ">[●] " : " [ ] ") + "BLE: Mesh_" + String(cfg.nodeShortName) + " " + String(mb).substring(9)).c_str());
  String scr = !isBle
    ? "Подключитесь к Wi-Fi без пароля и откройте в браузере 192.168.4.1, где можно полностью настроить плату | По кабелю Type-C (115200) в Serial USB Terminal (телефон), Мониторе порта Arduino IDE или PuTTY (ПК) отправьте команду: wifi ИМЯ ПАРОЛЬ для подключения к роутеру и доступа/настройки с любого устройства   "
    : "Установите Serial Bluetooth Terminal (Android) или Bluefruit Connect (iOS), подключитесь по BLE (NUS) и отправьте команду: wifi ИМЯ ПАРОЛЬ | По кабелю Type-C (115200) в Serial USB Terminal, Arduino IDE или PuTTY (ПК): wifi ИМЯ ПАРОЛЬ для подключения к роутеру и доступа/настройки с любого устройства   ";
  int tw = d->getUTF8Width(scr.c_str());
  int sh = (millis() / 38UL) % max(1, tw);
  d->setClipWindow(0, 43, 128, 53);
  d->drawUTF8(2 - sh, 51, scr.c_str());
  d->drawUTF8(2 - sh + tw, 51, scr.c_str());
  d->setMaxClipWindow();
  d->drawHLine(0, 54, 128);
  d->drawUTF8(2, 63, "PRG: Удерж=Переключить");
}

void drawVolumeOsdU8g2(U8G2* d) {
  d->clearBuffer(); d->drawRFrame(1, 1, 126, 62, 5);
  d->setFont(u8g2_font_6x12_t_cyrillic);
  if (state.volOsdMode == 0) {
    d->drawUTF8(14, 16, "ОБЩАЯ ГРОМКОСТЬ");
    d->drawRFrame(12, 24, 104, 16, 3);
    d->drawBox(15, 27, (cfg.audioVolPct * 98) / 100, 10);
    String pct = String(cfg.audioVolPct) + "% (LNC=Каналы)";
    d->drawUTF8((128 - d->getUTF8Width(pct.c_str())) / 2, 55, pct.c_str());
  } else {
    const char* nm[4] = { "Буд", "Сис", "ИИ", "Муз" };
    uint8_t vl[4] = { cfg.volAlarmPct, cfg.volSysPct, cfg.volAiPct, cfg.volMusicPct };
    bool blink = ((millis() / 300UL) % 2 == 0);
    d->setFont(u8g2_font_5x7_t_cyrillic);
    d->drawUTF8(8, 11, "МИКШЕР (LNC=Канал)");
    for (int i = 0; i < 4; i++) {
      int x = 8 + i * 29, bh = (vl[i] * 30) / 100;
      d->drawFrame(x + 4, 15, 12, 32);
      if (i != state.volOsdChan || blink) d->drawBox(x + 6, 45 - bh, 8, bh);
      d->drawUTF8(x + 2, 56, nm[i]);
    }
  }
}

void renderWeatherStormU8g2(U8G2* d, bool isOut, float rawP) {
  float p = isOut ? (1.0f - rawP) : rawP;
  auto drawDrop = [&](int cx, int cy, float sc) {
    int r = max(1, (int)lroundf(10.0f * sc));
    d->drawDisc(cx, cy + r / 2, r);
    d->drawTriangle(cx - r, cy + r / 2, cx + r, cy + r / 2, cx, cy - r - r / 2);
  };
  if (p < 0.25f) {
    float t = p / 0.25f;
    drawDrop(38, 32 + (int)lroundf(t * 6.0f), 1.0f - 0.15f * t);
    drawDrop(90, 32 + (int)lroundf(t * 6.0f), 1.0f - 0.15f * t);
  } else if (p < 0.65f) {
    float t = (p - 0.25f) / 0.40f;
    float sc = max(0.18f, 0.85f * (1.0f - t * 0.78f));
    int fall = (int)lroundf(t * 48.0f);
    for (int k = 0; k < 14; k++) {
      int bx = ((k * 37 + 19) % 140) - 6;
      int by = (((k * 29 + fall) % 76) - 6);
      int dx = (int)lroundf(64.0f + (bx - 64.0f) * (1.25f - t * 0.25f));
      if (sc > 0.32f) drawDrop(dx, by, sc);
      else d->drawLine(dx, by, dx - 1, by + 4);
    }
    if (t > 0.35f) {
      int cy = (int)lroundf(-10.0f + ((t - 0.35f) / 0.65f) * 18.0f);
      d->drawDisc(34, cy, 7); d->drawDisc(46, cy - 2, 9); d->drawDisc(60, cy, 8); d->drawDisc(74, cy - 1, 9); d->drawDisc(88, cy + 1, 7);
      d->drawBox(30, cy, 62, 6);
      int gy = (int)lroundf(70.0f - ((t - 0.35f) / 0.65f) * 10.0f);
      d->drawHLine(0, gy, 128); d->drawHLine(12, gy + 2, 42); d->drawHLine(72, gy + 3, 48);
    }
  } else if (p < 0.76f) {
    memset(d->getBufferPtr(), 0xFF, 1024);
  } else {
    float t = (p - 0.76f) / 0.24f;
    drawStaticContentU8g2(d, mtxTargetType, mtxTargetNode);
    uint8_t* buf = d->getBufferPtr(); int thr = (int)lroundf(t * 256.0f);
    for (int y = 0; y < 64; y++) { int idx = (y >> 3) * 128; for (int x = 0; x < 128; x++) if (((x * 61 + y * 131) & 255) > thr) buf[idx + x] &= ~(1 << (y & 7)); }
    int fall = (int)lroundf(t * 36.0f);
    for (int k = 0; k < 10; k++) { int rx = (k * 23 + 7) % 126, ry = (k * 19 + fall) % 60; d->drawLine(rx, ry, rx - 1, ry + 3); }
  }
}

void renderEquatorGlobeU8g2(U8G2* d, bool isOut, float rawP) {
  float p = isOut ? (1.0f - rawP) : rawP;
  auto drawGlobe = [&](int R, float rot, int dotThr, bool showMer) {
    int cx = 64, cy = 32;
    auto kp = [&](int x, int y) -> bool { return (dotThr <= 0) || (((x * 73 + y * 151 + (x ^ y) * 29) & 255) >= dotThr); };
    for (int a = 0; a < 360; a += 2) {
      float rd = a * 0.0174533f; int x = cx + (int)lroundf(cosf(rd) * R), y = cy + (int)lroundf(sinf(rd) * R);
      if (kp(x, y)) d->drawPixel(x, y);
    }
    for (int x = cx - R; x <= cx + R; x++) if (kp(x, cy)) d->drawPixel(x, cy);
    for (int s = -1; s <= 1; s += 2) {
      float lr = s * 35.0f * 0.0174533f; int py = cy + (int)lroundf(sinf(lr) * R), ph = (int)lroundf(cosf(lr) * R);
      for (int x = cx - ph; x <= cx + ph; x++) if (kp(x, py)) d->drawPixel(x, py);
    }
    if (showMer) {
      for (int m = 0; m < 4; m++) {
        float rx = cosf(rot + m * 0.785398f) * R;
        for (int t = -90; t <= 90; t += 4) {
          float tr = t * 0.0174533f;
          d->drawPixel(cx + (int)lroundf(cosf(tr) * rx), cy + (int)lroundf(sinf(tr) * R));
        }
      }
    }
  };
  if (p < 0.20f) {
    float t = p / 0.20f;
    if (t < 0.45f) {
      int h = max(1, (int)lroundf(26.0f * (1.0f - t / 0.45f)));
      d->drawRBox(23, 32 - h / 2, 30, h, min(6, h / 2)); d->drawRBox(75, 32 - h / 2, 30, h, min(6, h / 2));
    } else {
      float st = (t - 0.45f) / 0.55f;
      d->drawHLine((int)lroundf(23.0f * (1.0f - st)), 32, (int)lroundf(30.0f + 34.0f * st));
      d->drawHLine((int)lroundf(75.0f - 11.0f * st), 32, (int)lroundf(30.0f + 33.0f * st));
    }
  } else if (p < 0.45f) {
    float t = (p - 0.20f) / 0.25f;
    int R = (int)lroundf(64.0f - 34.0f * (t * t * (3.0f - 2.0f * t)));
    drawGlobe(R, t * 4.71239f, 0, true);
  } else if (p < 0.78f) {
    float t = (p - 0.45f) / 0.33f, rot = 4.71239f + t * 6.28318f;
    int sweepX = 64 + (int)lroundf(sinf(rot) * 64.0f);
    drawStaticContentU8g2(d, SLIDE_NTP, -1);
    uint8_t* buf = d->getBufferPtr(); float fp = min(1.0f, t * 1.05f);
    for (int y = 0; y < 64; y++) {
      int idx = (y >> 3) * 128;
      for (int x = 0; x < 128; x++) {
        float thr = fp * 0.72f + (abs(x - sweepX) < 18 ? 0.22f : 0.0f);
        if ((((x * 53 + y * 97) & 255) / 255.0f) >= thr) buf[idx + x] &= ~(1 << (y & 7));
      }
    }
    int earlyFade = (t > 0.45f) ? (int)lroundf(((t - 0.45f) / 0.55f) * 140.0f) : 0;
    drawGlobe(30, rot, earlyFade, true);
  } else {
    float t = (p - 0.78f) / 0.22f;
    drawStaticContentU8g2(d, SLIDE_NTP, -1);
    uint8_t* buf = d->getBufferPtr(); int thr = 184 + (int)lroundf(t * 72.0f);
    for (int y = 0; y < 64; y++) { int idx = (y >> 3) * 128; for (int x = 0; x < 128; x++) if (((x * 53 + y * 97) & 255) >= thr) buf[idx + x] &= ~(1 << (y & 7)); }
    drawGlobe(30, 10.99557f, 140 + (int)lroundf(t * 116.0f), false);
  }
}

void renderLoRaWavesU8g2(U8G2* d, bool isOut, float rawP) {
  float p = isOut ? (1.0f - rawP) : rawP;
  const int finalX[4] = {40, 52, 64, 76};
  const int wX_L[4]   = {32, 24, 16, 8};
  const int wX_R[4]   = {95, 103, 111, 119};
  const int wH[4]     = {13, 24, 36, 48};
  const int wB[4]     = {4, 5, 6, 7};
  const char* lets[4] = {"L", "o", "R", "a"};

  auto drawArc = [&](int cx, int cy, int h, int bend, bool isR, int dotThr) {
    int dir = isR ? 1 : -1, hh = h / 2, steps = max(12, hh * 3);
    for (int i = 0; i <= steps; i++) {
      float u = ((float)i / (float)steps) * 2.0f - 1.0f;
      int y = cy + (int)lroundf(u * hh);
      int x = cx + (int)lroundf(dir * sqrtf(max(0.0f, 1.0f - u * u)) * bend);
      for (int dx = 0; dx < 2; dx++) {
        int px = x + dx;
        if (dotThr <= 0 || (((px * 73 + y * 151 + (px ^ y) * 29) & 255) >= dotThr)) d->drawPixel(px, y);
      }
    }
  };
  auto drawWord = [&](int cnt, float spread, int fadeOut) {
    d->setFont(u8g2_font_logisoso18_tr);
    for (int i = 0; i < cnt; i++) {
      int lx = (int)lroundf(58.0f + (finalX[i] - 58.0f) * spread);
      d->drawStr(lx, 41, lets[i]);
    }
    if (fadeOut > 0) {
      uint8_t* buf = d->getBufferPtr();
      for (int y = 18; y < 46; y++) {
        int idx = (y >> 3) * 128;
        for (int x = 36; x < 92; x++) if (((x * 61 + y * 131 + (x ^ y) * 19) & 255) < fadeOut) buf[idx + x] &= ~(1 << (y & 7));
      }
    }
  };

  if (p < 0.22f) {
    float t = p / 0.22f;
    if (t < 0.25f) { d->drawRBox(23, 19, 30, 26, 5); d->drawRBox(75, 19, 30, 26, 5); }
    else {
      float st = (t - 0.25f) / 0.75f; int gap = max(1, (int)lroundf(st * 4.0f)), hw = max(8, 15 - gap / 2);
      d->drawRBox(23 - gap / 2, 19, hw, 26, 3); d->drawRBox(38 + (gap + 1) / 2, 19, hw, 26, 3);
      d->drawRBox(75 - gap / 2, 19, hw, 26, 3); d->drawRBox(90 + (gap + 1) / 2, 19, hw, 26, 3);
    }
  } else if (p < 0.36f) {
    float t = (p - 0.22f) / 0.14f, e = t * t * (3.0f - 2.0f * t);
    drawArc((int)lroundf(44 + (wX_L[0] - 44) * e), 32, (int)lroundf(26 + (wH[0] - 26) * e), (int)lroundf(2 + (wB[0] - 2) * e), false, 0);
    drawArc((int)lroundf(29 + (wX_L[1] - 29) * e), 32, (int)lroundf(26 + (wH[1] - 26) * e), (int)lroundf(2 + (wB[1] - 2) * e), false, 0);
    drawArc((int)lroundf(83 + (wX_R[0] - 83) * e), 32, (int)lroundf(26 + (wH[0] - 26) * e), (int)lroundf(2 + (wB[0] - 2) * e), true, 0);
    drawArc((int)lroundf(98 + (wX_R[1] - 98) * e), 32, (int)lroundf(26 + (wH[1] - 26) * e), (int)lroundf(2 + (wB[1] - 2) * e), true, 0);
    if (t > 0.65f) {
      int dot3 = (int)lroundf((1.0f - (t - 0.65f) / 0.35f) * 200.0f);
      drawArc(wX_L[2], 32, wH[2], wB[2], false, dot3); drawArc(wX_R[2], 32, wH[2], wB[2], true, dot3);
      drawWord(1, 0.0f, dot3);
    }
  } else if (p < 0.86f) {
    float t = (p - 0.36f) / 0.50f;
    int gapIdx = ((int)floorf(t * 10.0f)) % 4;
    drawWord(min(4, (int)floorf(t * 5.2f) + 1), min(1.0f, t * 1.45f), 0);
    for (int w = 0; w < 4; w++) {
      if (w == gapIdx) continue;
      drawArc(wX_L[w], 32, wH[w], wB[w], false, 0); drawArc(wX_R[w], 32, wH[w], wB[w], true, 0);
    }
  } else {
    float t = (p - 0.86f) / 0.14f; int fadeOut = (int)lroundf(t * 256.0f);
    drawStaticContentU8g2(d, SLIDE_LORA_INFO, -1);
    uint8_t* buf = d->getBufferPtr();
    for (int y = 0; y < 64; y++) { int idx = (y >> 3) * 128; for (int x = 0; x < 128; x++) if (((x * 53 + y * 97 + (x ^ y) * 29) & 255) >= fadeOut) buf[idx + x] &= ~(1 << (y & 7)); }
    drawWord(4, 1.0f, fadeOut);
    for (int w = 0; w < 4; w++) { drawArc(wX_L[w], 32, wH[w], wB[w], false, fadeOut); drawArc(wX_R[w], 32, wH[w], wB[w], true, fadeOut); }
  }
}

void renderNodesWavesU8g2(U8G2* d, bool isOut, float rawP) {
  float p = isOut ? (1.0f - rawP) : rawP;
  const int wR[4] = {22, 33, 44, 55};

  auto drawSeg = [&](int x0, int y0, int x1, int y1, int th, int dotThr) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
      for (int tx = 0; tx < th; tx++) for (int ty = 0; ty < th; ty++) {
        int px = x0 + tx, py = y0 + ty;
        if ((unsigned)px < 128 && (unsigned)py < 64) {
          if (dotThr <= 0 || (((px * 73 + py * 151 + (px ^ py) * 29) & 255) >= dotThr)) d->drawPixel(px, py);
        }
      }
      if (x0 == x1 && y0 == y1) break;
      int e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  };
  auto drawM = [&](int cx, int cy, int hw, int hh, int dotThr) {
    int th = (hw > 6) ? 2 : 1;
    drawSeg(cx - hw, cy + hh, cx - hw, cy - hh, th, dotThr);
    drawSeg(cx - hw, cy - hh, cx, cy + hh / 4, th, dotThr);
    drawSeg(cx, cy + hh / 4, cx + hw, cy - hh, th, dotThr);
    drawSeg(cx + hw, cy - hh, cx + hw, cy + hh, th, dotThr);
  };
  auto drawPolarArc = [&](int ox, int oy, float R, float azRad, float spanRad, int dotThr) {
    int steps = max(14, (int)lroundf(R * 2.2f));
    for (int i = 0; i <= steps; i++) {
      float a = azRad + (((float)i / (float)steps) - 0.5f) * spanRad;
      int x = ox + (int)lroundf(cosf(a) * R), y = oy + (int)lroundf(sinf(a) * R);
      for (int dx = 0; dx < 2; dx++) {
        int px = x + dx;
        if ((unsigned)px < 128 && (unsigned)y < 64) {
          if (dotThr <= 0 || (((px * 73 + y * 151 + (px ^ y) * 29) & 255) >= dotThr)) d->drawPixel(px, y);
        }
      }
    }
  };

  if (p < 0.20f) {
    float t = p / 0.20f, e = t * t * (3.0f - 2.0f * t);
    int wL = (int)lroundf(30.0f - 10.0f * e), hL = (int)lroundf(26.0f - 8.0f * e);
    int wR_e = (int)lroundf(30.0f + 6.0f * e), hR_e = (int)lroundf(26.0f + 8.0f * e);
    d->drawRBox(38 - wL / 2, 32 - hL / 2, wL, hL, 4);
    d->drawRBox(90 - wR_e / 2, 32 - hR_e / 2, wR_e, hR_e, 6);
  } else if (p < 0.42f) {
    float t = (p - 0.20f) / 0.22f, e = t * t * (3.0f - 2.0f * t);
    if (t < 0.45f) {
      float st = t / 0.45f;
      d->drawRBox(28, 23, 20, 18, 4);
      d->setDrawColor(0);
      int cutD = (int)lroundf(st * 12.0f);
      for (int dy = 0; dy < cutD; dy++) {
        int span = (int)lroundf((cutD - dy) * 0.65f);
        d->drawHLine(38 - span, 23 + dy, span * 2 + 1);
      }
      int legCut = (int)lroundf(st * 10.0f);
      if (legCut > 0) { d->drawVLine(33, 41 - legCut, legCut); d->drawVLine(43, 41 - legCut, legCut); }
      d->setDrawColor(1);
    } else {
      drawM(38, 32, 10, 9, 0);
    }
    int gap = max(1, (int)lroundf(e * 6.0f));
    if (t < 0.40f) {
      int hw = max(6, 17 - gap / 2);
      d->drawRBox(72 - gap / 2, 15, hw, 34, 4);
      d->drawRBox(90 + (gap + 1) / 2, 15, hw, 34, 4);
    } else {
      float st = (t - 0.40f) / 0.60f;
      drawPolarArc(38, 32, 42.0f + (wR[0] - 42.0f) * st, 0.0f, 0.95f, 0);
      drawPolarArc(38, 32, 58.0f + (wR[1] - 58.0f) * st, 0.0f, 0.95f, 0);
    }
  } else if (p < 0.84f) {
    float t = (p - 0.42f) / 0.42f;
    float dropE = min(1.0f, t * 1.6f), easeDrop = dropE * dropE * (3.0f - 2.0f * dropE);
    int gapIdx = ((int)floorf(t * 9.0f)) % 4;
    int my = 32 + (int)lroundf(16.0f * easeDrop);
    float az = -0.68f * easeDrop;
    drawM(38, my, 10, 9, 0);
    for (int w = 0; w < 4; w++) {
      if (w == gapIdx) continue;
      drawPolarArc(38, my, (float)wR[w], az, 1.05f, 0);
    }
  } else {
    float t = (p - 0.84f) / 0.16f; int fadeThr = (int)lroundf(t * 256.0f);
    drawStaticContentU8g2(d, SLIDE_NODES_LIST, -1);
    uint8_t* buf = d->getBufferPtr();
    for (int y = 0; y < 64; y++) { int idx = (y >> 3) * 128; for (int x = 0; x < 128; x++) if (((x * 53 + y * 97 + (x ^ y) * 29) & 255) >= fadeThr) buf[idx + x] &= ~(1 << (y & 7)); }
    drawM(38, 48, 10, 9, fadeThr);
    for (int w = 0; w < 4; w++) drawPolarArc(38, 48, (float)wR[w], -0.68f, 1.05f, fadeThr);
  }
}

void renderRadarScanU8g2(U8G2* d, bool isOut, float rawP) {
  float p = isOut ? (1.0f - rawP) : rawP;
  auto drawDotCircle = [&](int cx, int cy, int r, int dotThr) {
    if (r < 1) return;
    int steps = max(24, (int)lroundf(r * 6.5f));
    for (int i = 0; i < steps; i++) {
      float a = ((float)i / (float)steps) * 6.28318f;
      int x = cx + (int)lroundf(cosf(a) * r), y = cy + (int)lroundf(sinf(a) * r);
      if ((unsigned)x < 128 && (unsigned)y < 64) {
        if (dotThr <= 0 || (((x * 73 + y * 151 + (x ^ y) * 29) & 255) >= dotThr)) d->drawPixel(x, y);
      }
    }
  };
  auto drawUpArc = [&](int cx, int cy, float r) {
    for (int th = 0; th < 2; th++) {
      float rr = r + th;
      int steps = max(30, (int)lroundf(rr * 2.5f));
      for (int i = 0; i <= steps; i++) {
        float a = -2.67035f + ((float)i / (float)steps) * 2.19911f;
        d->drawPixel(cx + (int)lroundf(cosf(a) * rr), cy + (int)lroundf(sinf(a) * rr));
      }
    }
  };
  auto drawRig = [&](int cx, int cy, int pulseR, int pulseFade) {
    drawDotCircle(cx, cy, 20, 0);
    drawDotCircle(cx, cy, 10, 0);
    d->drawHLine(cx - 3, cy, 7); d->drawVLine(cx, cy - 3, 7);
    if (pulseR > 1) drawDotCircle(cx, cy, pulseR, pulseFade);
  };

  if (p < 0.24f) {
    float t = p / 0.24f;
    d->drawRBox(23, 19, 30, 26, 5); d->drawRBox(75, 19, 30, 26, 5);
    drawUpArc(64, 76, 14.0f + t * 88.0f);
  } else if (p < 0.68f) {
    float t = (p - 0.24f) / 0.44f, e = t * t * (3.0f - 2.0f * t);
    if (t < 0.50f) drawUpArc(64, 76, 14.0f + (t / 0.50f) * 92.0f);
    int ew = max(2, (int)lroundf(30.0f - 28.0f * e)), eh = max(2, (int)lroundf(26.0f - 24.0f * e));
    int er = min(5, min(ew, eh) / 2);
    int lx = (int)lroundf(38.0f + (54.0f - 38.0f) * e), rx = (int)lroundf(90.0f + (74.0f - 90.0f) * e);
    if (t < 0.92f) {
      d->drawRBox(lx - ew / 2, 32 - eh / 2, ew, eh, er);
      d->drawRBox(rx - ew / 2, 32 - eh / 2, ew, eh, er);
    }
    int cy = (int)lroundf(86.0f - 54.0f * e);
    int pulseR = (t > 0.45f) ? (int)lroundf(2.0f + ((t - 0.45f) / 0.55f) * 22.0f) : 0;
    drawRig(64, cy, pulseR, 70);
  } else {
    float t = (p - 0.68f) / 0.32f; int fadeThr = (int)lroundf(t * 256.0f);
    drawMapOrRadarU8g2(d, true);
    uint8_t* buf = d->getBufferPtr();
    for (int y = 0; y < 64; y++) { int idx = (y >> 3) * 128; for (int x = 0; x < 128; x++) if (((x * 53 + y * 97 + (x ^ y) * 29) & 255) >= fadeThr) buf[idx + x] &= ~(1 << (y & 7)); }
    int w1 = ((int)lroundf(t * 34.0f)) % 28, w2 = ((int)lroundf((t + 0.5f) * 34.0f)) % 28;
    int wFade = 60 + (int)lroundf(t * 160.0f);
    drawRig(64, 32, w1, wFade);
    drawDotCircle(64, 32, w2, wFade);
  }
}

void renderBatSparkU8g2(U8G2* d, bool isOut, float rawP) {
  float p = isOut ? (1.0f - rawP) : rawP;
  auto drawDotDisc = [&](int cx, int cy, int r, int dotThr) {
    for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++) {
      if (dx * dx + dy * dy <= r * r) {
        int px = cx + dx, py = cy + dy;
        if ((unsigned)px < 128 && (unsigned)py < 64) {
          if (dotThr <= 0 || (((px * 73 + py * 151 + (px ^ py) * 29) & 255) >= dotThr)) d->drawPixel(px, py);
        }
      }
    }
  };
  auto drawPoles = [&](int lx, int rx, int topY, int ballR, int dotThr) {
    for (int y = topY; y < 64; y++) {
      for (int dx = -1; dx <= 1; dx++) {
        int px1 = lx + dx, px2 = rx + dx;
        if (dotThr <= 0 || (((px1 * 73 + y * 151 + (px1 ^ y) * 29) & 255) >= dotThr)) d->drawPixel(px1, y);
        if (dotThr <= 0 || (((px2 * 73 + y * 151 + (px2 ^ y) * 29) & 255) >= dotThr)) d->drawPixel(px2, y);
      }
    }
    drawDotDisc(lx, topY, ballR, dotThr);
    drawDotDisc(rx, topY, ballR, dotThr);
    if (ballR >= 4 && dotThr < 120) {
      d->setDrawColor(0); d->drawPixel(lx - 2, topY - 2); d->drawPixel(rx - 2, topY - 2); d->setDrawColor(1);
    }
  };
  auto drawSpark = [&](int x1, int x2, int y, int seed, bool thick) {
    int px = x1, py = y;
    for (int i = 1; i <= 7; i++) {
      int nx = x1 + ((x2 - x1) * i) / 7;
      int jit = (i == 7) ? 0 : ((((seed * 37 + i * 91) ^ (seed >> 2)) % 13) - 6);
      int ny = y + jit;
      d->drawLine(px, py, nx, ny);
      if (thick) d->drawLine(px, py + 1, nx, ny + 1);
      if (i == 3 || i == 5) d->drawLine(nx, ny, nx + 3, ny + (jit >= 0 ? -4 : 4));
      px = nx; py = ny;
    }
  };

  if (p < 0.25f) {
    float t = p / 0.25f, e = t * t * (3.0f - 2.0f * t);
    int sw = max(3, (int)lroundf(30.0f - 27.0f * e));
    int by = (int)lroundf(45.0f + 19.0f * e), ty = (int)lroundf(19.0f + 5.0f * e);
    int r = min(6, sw / 2);
    d->drawRBox(38 - sw / 2, ty, sw, by - ty, r);
    d->drawRBox(90 - sw / 2, ty, sw, by - ty, r);
    int br = (int)lroundf(2.0f + 4.0f * e);
    drawDotDisc(38, ty + 2, br, 0);
    drawDotDisc(90, ty + 2, br, 0);
  } else if (p < 0.65f) {
    float t = (p - 0.25f) / 0.40f;
    drawPoles(38, 90, 26, 6, 0);
    int spTick = (int)floorf(t * 14.0f);
    if ((spTick % 2) == 0 || t > 0.65f) drawSpark(43, 85, 26, spTick + 1, t > 0.75f);
  } else if (p < 0.76f) {
    memset(d->getBufferPtr(), 0xFF, 1024);
  } else {
    float t = (p - 0.76f) / 0.24f; int fadeThr = (int)lroundf(t * 256.0f);
    drawStaticContentU8g2(d, SLIDE_BATTERY, -1);
    uint8_t* buf = d->getBufferPtr();
    for (int y = 0; y < 64; y++) { int idx = (y >> 3) * 128; for (int x = 0; x < 128; x++) if (((x * 53 + y * 97 + (x ^ y) * 29) & 255) >= fadeThr) buf[idx + x] &= ~(1 << (y & 7)); }
    drawPoles(38, 90, 26, 6, fadeThr);
  }
}

void renderWifiWavesU8g2(U8G2* d, bool isOut, float rawP) {
  float p = isOut ? (1.0f - rawP) : rawP;
  const int wX_L[4] = {46, 36, 26, 16};
  const int wX_R[4] = {81, 91, 101, 111};
  const int wH[4]   = {14, 24, 36, 48};
  const int wB[4]   = {4, 5, 6, 7};

  auto drawArc = [&](int cx, int cy, int h, int bend, bool isR, int dotThr) {
    int dir = isR ? 1 : -1, hh = h / 2, steps = max(12, hh * 3);
    for (int i = 0; i <= steps; i++) {
      float u = ((float)i / (float)steps) * 2.0f - 1.0f;
      int y = cy + (int)lroundf(u * hh);
      int x = cx + (int)lroundf(dir * sqrtf(max(0.0f, 1.0f - u * u)) * bend);
      for (int dx = 0; dx < 2; dx++) {
        int px = x + dx;
        if (dotThr <= 0 || (((px * 73 + y * 151 + (px ^ y) * 29) & 255) >= dotThr)) d->drawPixel(px, y);
      }
    }
  };
  auto drawCenterSym = [&](int fadeOut) {
    if (cfg.radio24Mode == 1) {
      for (int dx = 0; dx < 2; dx++) {
        d->drawVLine(63 + dx, 17, 31);
        d->drawLine(63 + dx, 17, 73 + dx, 25);
        d->drawLine(73 + dx, 25, 54 + dx, 39);
        d->drawLine(54 + dx, 25, 73 + dx, 39);
        d->drawLine(73 + dx, 39, 63 + dx, 47);
      }
    } else {
      d->setFont(u8g2_font_logisoso22_tr);
      d->drawStr(56, 43, "W");
    }
    if (fadeOut > 0) {
      uint8_t* buf = d->getBufferPtr();
      for (int y = 16; y < 48; y++) {
        int idx = (y >> 3) * 128;
        for (int x = 50; x < 78; x++) if (((x * 61 + y * 131 + (x ^ y) * 19) & 255) < fadeOut) buf[idx + x] &= ~(1 << (y & 7));
      }
    }
  };

  if (p < 0.22f) {
    float t = p / 0.22f;
    if (t < 0.25f) { d->drawRBox(23, 19, 30, 26, 5); d->drawRBox(75, 19, 30, 26, 5); }
    else {
      float st = (t - 0.25f) / 0.75f; int gap = max(1, (int)lroundf(st * 4.0f)), hw = max(8, 15 - gap / 2);
      d->drawRBox(23 - gap / 2, 19, hw, 26, 3); d->drawRBox(38 + (gap + 1) / 2, 19, hw, 26, 3);
      d->drawRBox(75 - gap / 2, 19, hw, 26, 3); d->drawRBox(90 + (gap + 1) / 2, 19, hw, 26, 3);
    }
  } else if (p < 0.36f) {
    float t = (p - 0.22f) / 0.14f, e = t * t * (3.0f - 2.0f * t);
    drawArc((int)lroundf(44 + (wX_L[0] - 44) * e), 32, (int)lroundf(26 + (wH[0] - 26) * e), (int)lroundf(2 + (wB[0] - 2) * e), false, 0);
    drawArc((int)lroundf(29 + (wX_L[1] - 29) * e), 32, (int)lroundf(26 + (wH[1] - 26) * e), (int)lroundf(2 + (wB[1] - 2) * e), false, 0);
    drawArc((int)lroundf(83 + (wX_R[0] - 83) * e), 32, (int)lroundf(26 + (wH[0] - 26) * e), (int)lroundf(2 + (wB[0] - 2) * e), true, 0);
    drawArc((int)lroundf(98 + (wX_R[1] - 98) * e), 32, (int)lroundf(26 + (wH[1] - 26) * e), (int)lroundf(2 + (wB[1] - 2) * e), true, 0);
    if (t > 0.55f) {
      int dot3 = (int)lroundf((1.0f - (t - 0.55f) / 0.45f) * 200.0f);
      drawArc(wX_L[2], 32, wH[2], wB[2], false, dot3); drawArc(wX_R[2], 32, wH[2], wB[2], true, dot3);
      drawCenterSym(dot3);
    }
  } else if (p < 0.86f) {
    float t = (p - 0.36f) / 0.50f;
    int gapIdx = ((int)floorf(t * 10.0f)) % 4;
    drawCenterSym(0);
    for (int w = 0; w < 4; w++) {
      if (w == gapIdx) continue;
      drawArc(wX_L[w], 32, wH[w], wB[w], false, 0); drawArc(wX_R[w], 32, wH[w], wB[w], true, 0);
    }
  } else {
    float t = (p - 0.86f) / 0.14f; int fadeOut = (int)lroundf(t * 256.0f);
    drawStaticContentU8g2(d, SLIDE_WIFI, -1);
    uint8_t* buf = d->getBufferPtr();
    for (int y = 0; y < 64; y++) { int idx = (y >> 3) * 128; for (int x = 0; x < 128; x++) if (((x * 53 + y * 97 + (x ^ y) * 29) & 255) >= fadeOut) buf[idx + x] &= ~(1 << (y & 7)); }
    drawCenterSym(fadeOut);
    for (int w = 0; w < 4; w++) { drawArc(wX_L[w], 32, wH[w], wB[w], false, fadeOut); drawArc(wX_R[w], 32, wH[w], wB[w], true, fadeOut); }
  }
}

void renderSlideU8g2(U8G2* d, const SlideItem &s) {
  if (cfg.cleanBootMode) { drawCleanBootU8g2(d); return; }
  d->clearBuffer(); float rawP = constrain((float)(millis() - lastSlideSwitchMs) / (float)max(1UL, currentSlideDurationMs), 0.0f, 1.0f);
  float easeP = (rawP < 0.5f) ? (4.0f * rawP * rawP * rawP) : (1.0f - powf(-2.0f * rawP + 2.0f, 3.0f) / 2.0f);
  if (s.type == SLIDE_FACE) drawRoboEyesU8g2(d);
  else if ((s.type == SLIDE_TRANS_DOWN || s.type == SLIDE_TRANS_UP) && s.variant == 1) {
    float p = (s.type == SLIDE_TRANS_DOWN) ? easeP : (1.0f - easeP);
    if (p < 0.5f) {
      float t = p * 2.0f; int h = (int)lroundf(eyeCurH * (1.0f - t));
      if (h > 0) { d->drawRBox(38 + (int)eyeCurX - 15, 32 + (int)eyeCurY - h / 2, 30, h, min(6, h / 2)); d->drawRBox(90 + (int)eyeCurX - 15, 32 + (int)eyeCurY - h / 2, 30, h, min(6, h / 2)); }
    } else {
      float t = (p - 0.5f) * 2.0f; drawMatrix3x4U8g2(d);
      uint8_t* buf = d->getBufferPtr(); int thr = (int)(t * 255.0f);
      for (int y = 0; y < 64; y++) { int idx = (y >> 3) * 128; for (int x = 0; x < 128; x++) if (((x * 53 + y * 97) & 255) > thr) buf[idx + x] &= ~(1 << (y & 7)); }
    }
  } else if (s.type == SLIDE_TRANS_ACLOCK_IN || s.type == SLIDE_TRANS_ACLOCK_OUT) {
    float p = (s.type == SLIDE_TRANS_ACLOCK_IN) ? easeP : (1.0f - easeP);
    int cx = 64, cy = 32, r = (int)lroundf(30.0f * p);
    if (r > 3) { if (cfg.analogShape == 1) d->drawFrame(cx - r, cy - r, r * 2, r * 2); else d->drawCircle(cx, cy, r); }
    int tL = (cfg.analogBoxPos == 1) ? 16 : (cx - 14), tR = (cfg.analogBoxPos == 1) ? 112 : (cx + 14);
    int lx = (int)lroundf((38.0f + eyeCurX) + (tL - (38.0f + eyeCurX)) * p);
    int rx = (int)lroundf((90.0f + eyeCurX) + (tR - (90.0f + eyeCurX)) * p);
    int ew = max(14, (int)lroundf(30.0f - 10.0f * p)), eh = max(8, (int)lroundf(eyeCurH + (8.0f - eyeCurH) * p));
    d->drawRFrame(lx - ew / 2, cy - eh / 2, ew, eh, 2); d->drawRFrame(rx - ew / 2, cy - eh / 2, ew, eh, 2);
  } else if (s.type == SLIDE_TRANS_DOWN || s.type == SLIDE_TRANS_UP) {
    float p = (s.type == SLIDE_TRANS_DOWN) ? easeP : (1.0f - easeP);
    String aiTitle = (state.runtimeAiName.length() > 0) ? state.runtimeAiName : String(cfg.aiName); aiTitle.trim(); if (aiTitle.length() == 0) aiTitle = "AI";
    d->setFont(u8g2_font_6x12_t_cyrillic); int aiW = d->getUTF8Width(aiTitle.c_str()), aiX = max(44, 126 - aiW), mCenterX = 2 + (aiX - 4) / 2;
    float sLx = 38.0f + eyeCurX, sRx = 90.0f + eyeCurX, sY = 32.0f + eyeCurY;
    int cw = max(4, (int)lroundf(30.0f - 23.0f * p)), ch = max(2, (int)lroundf(eyeCurH * (1.0f - 0.68f * p))), cr = min(2, min(cw, ch) / 2);
    d->drawRBox((int)lroundf(sLx + ((mCenterX - 6.0f) - sLx) * p) - cw / 2, (int)lroundf(sY + (56.0f - sY) * p) - ch / 2, cw, ch, cr);
    d->drawRBox((int)lroundf(sRx + ((mCenterX + 5.0f) - sRx) * p) - cw / 2, (int)lroundf(sY + (56.0f - sY) * p) - ch / 2, cw, ch, cr);
    if (p > 0.45f) d->drawRFrame(2, 1, 124, max(8, (int)lroundf(43.0f * p)), 5);
    if (p > 0.65f) d->drawUTF8(aiX, 62, aiTitle.c_str());
  } else if (s.type == SLIDE_TRANS_CLOCK_IN || s.type == SLIDE_TRANS_CLOCK_OUT || s.type == SLIDE_TRANS_ALARM_IN || s.type == SLIDE_TRANS_ALARM_OUT) {
    bool isClk = (s.type == SLIDE_TRANS_CLOCK_IN || s.type == SLIDE_TRANS_CLOCK_OUT);
    float p = (s.type == SLIDE_TRANS_CLOCK_IN || s.type == SLIDE_TRANS_ALARM_IN) ? easeP : (1.0f - easeP);
    char ab[8]; snprintf(ab, sizeof(ab), "%02u:%02u", cfg.alarmHour, cfg.alarmMin);
    String tStr = isClk ? formatTimeHM(getActiveLocalTime()) : String(ab), hh = tStr.substring(0, 2), mm = tStr.substring(3, 5);
    int cxL = (int)lroundf((38.0f + eyeCurX) + (36.0f - (38.0f + eyeCurX)) * p), cxR = (int)lroundf((90.0f + eyeCurX) + (92.0f - (90.0f + eyeCurX)) * p), cy = (int)lroundf((32.0f + eyeCurY) + (25.0f - (32.0f + eyeCurY)) * p);
    if (p < 0.6f) { float bp = p / 0.6f; int cw = (int)lroundf(30.0f + 14.0f * bp), ch = max(2, (int)lroundf(eyeCurH + (28.0f - eyeCurH) * bp)); d->drawRBox(cxL - cw / 2, cy - ch / 2, cw, ch, min(5, ch / 2)); d->drawRBox(cxR - cw / 2, cy - ch / 2, cw, ch, min(5, ch / 2)); }
    else { d->setFont(isClk ? u8g2_font_logisoso28_tr : u8g2_font_logisoso24_tr); d->drawStr(cxL - d->getStrWidth(hh.c_str()) / 2, cy + 13, hh.c_str()); d->drawStr(cxR - d->getStrWidth(mm.c_str()) / 2, cy + 13, mm.c_str()); if (p > 0.8f) d->drawStr(64 - d->getStrWidth(":") / 2, cy + 11, ":"); }
    if (isClk) { String dStr = formatDateDow(getActiveLocalTime()); d->setFont(u8g2_font_6x12_t_cyrillic); d->drawUTF8((128 - d->getUTF8Width(dStr.c_str())) / 2, (int)lroundf(74.0f - 16.0f * p), dStr.c_str()); }
  } else if (s.type == SLIDE_TRANS_TIMER_IN || s.type == SLIDE_TRANS_TIMER_OUT) {
    float p = (s.type == SLIDE_TRANS_TIMER_IN) ? easeP : (1.0f - easeP), sLx = 38.0f + eyeCurX, sRx = 90.0f + eyeCurX, sY = 32.0f + eyeCurY;
    int cw = max(4, (int)lroundf(30.0f - 23.0f * p)), ch = max(2, (int)lroundf(eyeCurH * (1.0f - 0.68f * p)));
    d->drawRBox((int)lroundf(sLx + (105.5f - sLx) * p) - cw / 2, (int)lroundf(sY + (7.0f - sY) * p) - ch / 2, cw, ch, 1);
    d->drawRBox((int)lroundf(sRx + (116.5f - sRx) * p) - cw / 2, (int)lroundf(sY + (7.0f - sY) * p) - ch / 2, cw, ch, 1);
    if (p > 0.65f) { d->setFont(u8g2_font_5x7_t_cyrillic); d->drawUTF8(4, 9, "ТАЙМЕР"); }
  } else if (s.type == SLIDE_TRANS_CAL_IN || s.type == SLIDE_TRANS_CAL_OUT) renderTunnelToCalU8g2(d, (s.type == SLIDE_TRANS_CAL_OUT), rawP);
  else if (s.type == SLIDE_TRANS_MTX_IN || s.type == SLIDE_TRANS_MTX_OUT) renderMatrixDissolveU8g2(d, (s.type == SLIDE_TRANS_MTX_OUT), s.variant, rawP);
  else if (s.type == SLIDE_TRANS_CHAT_IN || s.type == SLIDE_TRANS_CHAT_OUT) renderChatTransU8g2(d, (s.type == SLIDE_TRANS_CHAT_OUT), rawP);
  else if (s.type == SLIDE_TRANS_WTH_IN || s.type == SLIDE_TRANS_WTH_OUT) renderWeatherStormU8g2(d, (s.type == SLIDE_TRANS_WTH_OUT), rawP);
  else if (s.type == SLIDE_TRANS_NTP_IN || s.type == SLIDE_TRANS_NTP_OUT) renderEquatorGlobeU8g2(d, (s.type == SLIDE_TRANS_NTP_OUT), rawP);
  else if (s.type == SLIDE_TRANS_LORA_IN || s.type == SLIDE_TRANS_LORA_OUT) renderLoRaWavesU8g2(d, (s.type == SLIDE_TRANS_LORA_OUT), rawP);
  else if (s.type == SLIDE_TRANS_NODES_IN || s.type == SLIDE_TRANS_NODES_OUT) renderNodesWavesU8g2(d, (s.type == SLIDE_TRANS_NODES_OUT), rawP);
  else if (s.type == SLIDE_TRANS_RADAR_IN || s.type == SLIDE_TRANS_RADAR_OUT) renderRadarScanU8g2(d, (s.type == SLIDE_TRANS_RADAR_OUT), rawP);
  else if (s.type == SLIDE_TRANS_BAT_IN || s.type == SLIDE_TRANS_BAT_OUT) renderBatSparkU8g2(d, (s.type == SLIDE_TRANS_BAT_OUT), rawP);
  else if (s.type == SLIDE_TRANS_WIFI_IN || s.type == SLIDE_TRANS_WIFI_OUT) renderWifiWavesU8g2(d, (s.type == SLIDE_TRANS_WIFI_OUT), rawP);
  else if (s.type == SLIDE_STATUS) {

    String aiTitle = (state.runtimeAiName.length() > 0) ? state.runtimeAiName : String(cfg.aiName); aiTitle.trim(); if (aiTitle.length() == 0) aiTitle = "AI";
    d->setFont(u8g2_font_6x12_t_cyrillic); int aiW = d->getUTF8Width(aiTitle.c_str()), aiX = max(44, 126 - aiW), mCenterX = 2 + (aiX - 4) / 2;
    d->drawRFrame(2, 1, 124, 43, 6); int tailX = constrain(aiX + aiW / 2, 14, 114); d->setDrawColor(0); d->drawHLine(tailX - 4, 43, 9); d->setDrawColor(1); d->drawLine(tailX - 4, 43, tailX, 48); d->drawLine(tailX + 4, 43, tailX, 48);
    int ox = (int)lroundf(eyeCurX * 0.25f), oy = (int)lroundf(eyeCurY * 0.2f), eh = max(2, (int)lroundf(eyeCurH * 0.32f));
    d->drawRBox(mCenterX - 9 + ox, 56 + oy - eh / 2, 7, eh, 1); d->drawRBox(mCenterX + 2 + ox, 56 + oy - eh / 2, 7, eh, 1); d->drawUTF8(aiX, 62, aiTitle.c_str());
    String tmPref = formatTimeHMBlink() + " ";
    if (curDiagNodeType >= 0) {
      unsigned long el = millis() - lastSlideSwitchMs;
      if (curSysMsgIco16 >= 0) drawIcon16x16U8g2(d, 7, 3, curSysMsgIco16);
      d->drawUTF8(26, 15, curSysMsgLine1.c_str());
      for (int k = 0; k < min(5, (int)(el / 1000UL) + 1); k++) d->drawDisc(32 + k * 15, 25, 2);
      if (el >= 5200UL) { String l2 = tmPref + curSysMsgLine2; d->drawUTF8(max(6, (128 - d->getUTF8Width(l2.c_str())) / 2), 39, l2.c_str()); }
    } else if (curSysMsgLine2.length() > 0) {
      int w1 = d->getUTF8Width(curSysMsgLine1.c_str()), tot1 = (curSysMsgIco16 >= 0 ? 18 : 0) + w1;
      int x1 = max(6, (128 - tot1) / 2);
      if (curSysMsgIco16 >= 0) drawIcon16x16U8g2(d, x1, 4, curSysMsgIco16);
      d->drawUTF8(x1 + (curSysMsgIco16 >= 0 ? 18 : 0), 16, curSysMsgLine1.c_str());
      String l2 = tmPref + curSysMsgLine2;
      int w2 = d->getUTF8Width(l2.c_str()), x2 = max(6, (128 - w2 - (curSysTrend != 0 ? 10 : 0)) / 2);
      d->drawUTF8(x2, 36, l2.c_str());
      if (curSysTrend == 1) d->drawTriangle(x2 + w2 + 2, 35, x2 + w2 + 6, 29, x2 + w2 + 10, 35);
      else if (curSysTrend == -1) d->drawTriangle(x2 + w2 + 2, 29, x2 + w2 + 6, 35, x2 + w2 + 10, 29);
    } else { String l1 = tmPref + curSysMsgLine1; d->drawUTF8(max(4, (128 - d->getUTF8Width(l1.c_str())) / 2), 28, l1.c_str()); }
  } else if (s.type == SLIDE_ALARM || s.type == SLIDE_CLOCK) {
    bool isClk = (s.type == SLIDE_CLOCK);
    if (!isClk) { d->setFont(u8g2_font_5x7_t_cyrillic); d->drawUTF8(26, 9, "БУДИЛЬНИК"); d->drawDisc(91, 5, 3); d->drawBox(88, 5, 7, 4); d->drawHLine(87, 9, 9); }
    char ab[8]; snprintf(ab, sizeof(ab), "%02u:%02u", cfg.alarmHour, cfg.alarmMin);
    String tStr = isClk ? formatTimeHM(getActiveLocalTime()) : String(ab), hh = tStr.substring(0, 2), mm = tStr.substring(3, 5);
    int ox = (int)lroundf(eyeCurX * 0.45f), oy = (int)lroundf(eyeCurY * 0.35f);
    if (eyeBlinkPhase > 0 && (int)eyeCurH < 6) { d->drawRBox(36 + ox - 18, 26 + oy - 2, 36, 4, 1); d->drawRBox(92 + ox - 18, 26 + oy - 2, 36, 4, 1); }
    else { d->setFont(isClk ? u8g2_font_logisoso28_tr : u8g2_font_logisoso24_tr); d->drawStr(36 + ox - d->getStrWidth(hh.c_str()) / 2, 38 + oy, hh.c_str()); d->drawStr(92 + ox - d->getStrWidth(mm.c_str()) / 2, 38 + oy, mm.c_str()); if ((millis() / 500) % 2 == 0) d->drawStr(64 + ox - d->getStrWidth(":") / 2, 36 + oy, ":"); }
    d->setFont(isClk ? u8g2_font_6x12_t_cyrillic : u8g2_font_5x7_t_cyrillic);
    if (isClk) { String dStr = formatDateDow(getActiveLocalTime()); d->drawUTF8((128 - d->getUTF8Width(dStr.c_str())) / 2 + (ox / 3), 58, dStr.c_str()); }
    else { const char* wNames[7] = {"ПН","ВТ","СР","ЧТ","ПТ","СБ","ВС"}; for (int i = 0; i < 7; i++) if (cfg.alarmDaysMask & (1 << i)) d->drawUTF8(4 + i * 18, 61, wNames[i]); }
  } else if (s.type == SLIDE_TIMER) {
    d->setFont(u8g2_font_5x7_t_cyrillic); d->drawUTF8(4, 9, "ТАЙМЕР");
    int ox = (int)lroundf(eyeCurX * 0.25f), oy = (int)lroundf(eyeCurY * 0.2f), eh = max(2, (int)lroundf(eyeCurH * 0.32f));
    d->drawRBox(102 + ox, 7 + oy - eh / 2, 7, eh, 1); d->drawRBox(113 + ox, 7 + oy - eh / 2, 7, eh, 1);
    long remMs = (state.timerEndMs > millis()) ? (long)(state.timerEndMs - millis()) : 0L;
    uint32_t totSec = (uint32_t)(remMs / 1000L), hh = totSec / 3600UL, mm = (totSec % 3600UL) / 60UL, ss = totSec % 60UL, cs = (uint32_t)((remMs % 1000L) / 10L);
    d->drawHLine(27, 16, 9); d->drawHLine(27, 26, 9); d->drawLine(28, 17, 34, 25); d->drawLine(34, 17, 28, 25);
    char hmBuf[12], ssssBuf[8]; snprintf(hmBuf, sizeof(hmBuf), "%02lu:%02lu", (unsigned long)hh, (unsigned long)mm); snprintf(ssssBuf, sizeof(ssssBuf), "%02lu%02lu", (unsigned long)ss, (unsigned long)cs);
    d->setFont(u8g2_font_7x14B_tr); d->drawStr(44, 26, hmBuf); d->setFont(u8g2_font_logisoso28_tr); d->drawStr((128 - d->getStrWidth(ssssBuf)) / 2, 61, ssssBuf);
  }  else if (s.type == SLIDE_CALENDAR) drawCalendarSlideU8g2(d, ((millis() / 500UL) % 2 == 0));
  else if (s.type == SLIDE_ANALOG_CLOCK) drawAnalogClockU8g2(d);
  else if (s.type == SLIDE_MATRIX_STATUS) drawMatrix3x4U8g2(d);
  else if (s.type == SLIDE_MAP) drawMapOrRadarU8g2(d, false);
  else if (s.type == SLIDE_RADAR) drawMapOrRadarU8g2(d, true);
  else if (s.type == SLIDE_TRANS_LNC_IN || s.type == SLIDE_TRANS_LNC_OUT) renderLauncherPortalU8g2(d, (s.type == SLIDE_TRANS_LNC_OUT), rawP);
  else if (s.type == SLIDE_LAUNCHER) drawLauncherU8g2(d);
  else drawStaticContentU8g2(d, s.type, s.loraNodeIdx);
}
void updateDisplays() {
  static unsigned long lastBrightChkMs = 0;
  if (state.brightnessDirty || (millis() - lastBrightChkMs >= 30000UL)) { state.brightnessDirty = false; lastBrightChkMs = millis(); applyDisplayBrightness(); }
  if (carouselDeck.empty()) rebuildCarousel();
  if (state.nextSlideRequested) {
    state.nextSlideRequested = false;
    nextCarouselSlide();
    while (!carouselDeck.empty() && isTransSlide(carouselDeck.at(currentSlideIndex % carouselDeck.size()).type)) nextCarouselSlide();
  }
  if (state.newChatAlert && cfg.chatScreenEnabled) { state.newChatAlert = false; rebuildCarousel(); for (size_t i = 0; i < carouselDeck.size(); i++) if (carouselDeck.at(i).type == SLIDE_CHAT) { currentSlideIndex = (int)i; lastSlideSwitchMs = millis(); currentSlideDurationMs = 10000UL; break; } }
  SlideItem curCheck = carouselDeck.at(currentSlideIndex % carouselDeck.size());
  bool autoAdvance = (!cfg.manualCarousel || isTransSlide(curCheck.type));
  if (autoAdvance && !state.menuOpen && !state.launcherActive && (millis() - lastSlideSwitchMs >= currentSlideDurationMs)) nextCarouselSlide();
  else if (cfg.manualCarousel && !state.menuOpen && !state.launcherActive) {
    bool isClkGrp = (curCheck.type == SLIDE_FACE || curCheck.type == SLIDE_CLOCK || curCheck.type == SLIDE_ANALOG_CLOCK);
    if (cfg.manualClockMode) {
      if (isClkGrp) {
        state.manualLeaveClockMs = 0;
        if (state.manualSubSwitchMs == 0) state.manualSubSwitchMs = millis();
        if (millis() - state.manualSubSwitchMs >= currentSlideDurationMs) {
          state.manualSubSwitchMs = millis(); lastSlideSwitchMs = millis();
          currentSlideDurationMs = random(3000, 15001);
          state.manualSubStep = (state.manualSubStep + 1) % 4;
          SlideType seq[4] = { SLIDE_CLOCK, SLIDE_FACE, SLIDE_ANALOG_CLOCK, SLIDE_FACE };
          for (size_t i = 0; i < carouselDeck.size(); i++) if (carouselDeck.at(i).type == seq[state.manualSubStep]) { currentSlideIndex = (int)i; break; }
        }
      } else {
        if (state.manualLeaveClockMs == 0) state.manualLeaveClockMs = millis();
        unsigned long retMs = (unsigned long)constrain((int)cfg.manualClockRetMin, 1, 9) * 60000UL;
        if (millis() - state.manualLeaveClockMs >= retMs) {
          state.manualLeaveClockMs = 0; state.manualSubStep = 0; state.manualSubSwitchMs = millis(); lastSlideSwitchMs = millis();
          for (size_t i = 0; i < carouselDeck.size(); i++) if (carouselDeck.at(i).type == SLIDE_CLOCK) { currentSlideIndex = (int)i; break; }
        }
      }
    }
    if (!cfg.manualClockMode || !isClkGrp) {
      if (millis() - lastSlideSwitchMs >= currentSlideDurationMs) {
        lastSlideSwitchMs = millis(); currentSlideDurationMs = random(3000, 15001);
        if (curCheck.type == SLIDE_STATUS) pickNextSystemMessage();
      }
    }
  }
  SlideItem activeSlide = state.launcherActive ? SlideItem{SLIDE_LAUNCHER, -1, 0} : carouselDeck.at(currentSlideIndex % carouselDeck.size());
  state.weatherSlideActive = (activeSlide.type == SLIDE_HOME || activeSlide.type == SLIDE_EXT_SENSOR || activeSlide.type == SLIDE_NET || activeSlide.type == SLIDE_LORA);
  state.chatSlideActive = (activeSlide.type == SLIDE_CHAT);
  bool anim = isAnimSlide(activeSlide.type); static unsigned long lastRenderMs = 0;
  if (millis() - lastRenderMs < (anim ? 16UL : 200UL)) return;
  lastRenderMs = millis(); if (anim) updateRoboEyesPhysics();
  auto drawOverlayU8g2 = [&](U8G2* d) {
    if (state.menuOpen) {
          bool en = (cfg.uiLang == 1);
      String hdr = en ? "MENU" : "МЕНЮ", rows[7]; uint8_t cnt = 0;
      uint8_t lv = state.menuLevel, sb = state.menuSub;
      if (lv == 0) {
        cnt = 7; rows[0] = en ? "<- Exit" : "<- Выход";
        rows[1] = (en ? "Radio 2.4 (" : "Радио 2.4 (") + String(cfg.radio24Mode == 0 ? "Wi-Fi" : (cfg.radio24Mode == 1 ? "BLE" : "OFF")) + ")";
        rows[2] = en ? "Clock & Timers >" : "Часы и Таймеры >";
        rows[3] = en ? "Display & Mode >" : "Экран и Режим >";
        rows[4] = en ? "Jarvis AI >" : "Джарвис (ИИ) >";
        rows[5] = en ? "PRG Clicks Help >" : "Клики PRG (Спр.) >";
        rows[6] = en ? "Reboot" : "Перезагрузка";
      } else if (lv == 1 && sb == 5) {
        hdr = "КЛИКИ КНОПКИ PRG"; cnt = 6; rows[0] = "<- Назад";
        rows[1] = "1:Слайд  2:Скан";
        rows[2] = "3:Ярк.   4:Будил.";
        rows[3] = "5:OLED Сон (1=Вкл)";
        rows[4] = "6:2.4G   7:Погода";
        rows[5] = "8:Инв 9:Тмр 10:А/Р";
      }
 else if (lv == 1 && sb == 1) {
        hdr = "РАДИО 2.4 ГГЦ"; cnt = 6; rows[0] = "<- Назад";
        rows[1] = String(cfg.radio24Mode == 0 ? "* " : "  ") + "Wi-Fi";
        rows[2] = String(cfg.radio24Mode == 1 ? "* " : "  ") + "BLE";
        rows[3] = String(cfg.radio24Mode == 2 ? "* " : "  ") + "ВЫКЛ (Только LoRa)";
        rows[4] = "Точка доступа AP";
        rows[5] = "WPS (Кнопка роут.)";
      }
 else if (lv == 1 && sb == 2) {
        hdr = "ЧАСЫ И ТАЙМЕРЫ"; cnt = 4; rows[0] = "<- Назад";
        rows[1] = "Таймер >"; rows[2] = "Будильник >"; rows[3] = "Дата / Время >";
      } else if (lv == 1 && sb == 3) {
        hdr = "ЭКРАН И РЕЖИМ"; cnt = 4; rows[0] = "<- Назад";
        rows[1] = "Яркость: " + String((cfg.internalOledBrightness * 100) / 255) + "%";
        rows[2] = "Инверсия: " + String(cfg.invertDisplay ? "ВКЛ" : "ВЫКЛ");
        rows[3] = "Карусель: " + String(cfg.manualCarousel ? "Ручн (Р)" : "Авто (А)");
      } else if (lv == 1 && sb == 4) {
        hdr = "ДЖАРВИС (ИИ)"; cnt = 3; rows[0] = "<- Назад";
        rows[1] = "Слушай (Запрос)"; rows[2] = "Озвучка: " + String(cfg.forwardLoraToVoice ? "ВКЛ" : "ВЫКЛ");
      } else if (lv == 2 && sb == 0) {
        uint32_t s = state.timerRemainingSec; char tb[20]; snprintf(tb, sizeof(tb), "%02lu:%02lu:%02lu", s / 3600, (s % 3600) / 60, s % 60);
        hdr = "ТАЙМЕР " + String(tb); cnt = 6; rows[0] = "<- Назад";
        rows[1] = state.timerRunning ? "Пауза / Стоп" : "Старт";
        rows[2] = "Сброс (00:00:00)"; rows[3] = "+1 минута"; rows[4] = "+5 минут"; rows[5] = "+1 час";
      } else if (lv == 2 && sb == 1) {
        char ab[12]; snprintf(ab, sizeof(ab), "%02d:%02d", cfg.alarmHour, cfg.alarmMin);
        hdr = "БУДИЛЬНИК " + String(ab); cnt = 3; rows[0] = "<- Назад";
        rows[1] = "Часы (+1 ч)"; rows[2] = "Минуты (+5 мин)";
      } else if (lv == 2 && sb == 2) {
        time_t loc = getActiveLocalTime(); struct tm ti; gmtime_r(&loc, &ti); char db[24];
        snprintf(db, sizeof(db), "%02d.%02d.%02d %02d:%02d", ti.tm_mday, ti.tm_mon + 1, (ti.tm_year + 1900) % 100, ti.tm_hour, ti.tm_min);
        hdr = String(db); cnt = 6; rows[0] = "<- Назад";
        rows[1] = "Час (+1)"; rows[2] = "Минуты (+1)"; rows[3] = "День (+1)"; rows[4] = "Месяц (+1)"; rows[5] = "Год (+1)";
      }
      d->clearBuffer(); d->setFont(u8g2_font_6x12_t_cyrillic); d->drawUTF8(2, 10, hdr.c_str()); d->drawHLine(0, 12, 128);
      int start = max(0, (int)state.menuIdx - 2);
      for (int k = 0; k < 4 && (start + k) < cnt; k++) {
        int idx = start + k, y = 24 + k * 12;
        if (idx == state.menuIdx) { d->drawBox(0, y - 9, 128, 11); d->setDrawColor(0); d->drawUTF8(4, y, rows[idx].c_str()); d->setDrawColor(1); }
        else d->drawUTF8(4, y, rows[idx].c_str());
      }
    } else if (state.volOsdUntilMs > millis()) {
      drawVolumeOsdU8g2(d);
    } else if (millis() < state.osdUntil) {
      d->clearBuffer(); d->drawRFrame(1, 1, 126, 62, 5); d->setFont(u8g2_font_6x12_t_cyrillic);
      if (state.osdType == 6) {
        if (cfg.radio24Mode == 0) { d->drawDisc(64, 38, 3); d->drawCircle(64, 38, 10, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT); d->drawCircle(64, 38, 18, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT); d->drawCircle(64, 38, 26, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT); }
        else if (cfg.radio24Mode == 1) { d->drawVLine(64, 8, 34); d->drawLine(64, 8, 76, 17); d->drawLine(76, 17, 52, 33); d->drawLine(52, 17, 76, 33); d->drawLine(76, 33, 64, 42); }
        else { d->drawVLine(64, 10, 30); d->drawLine(56, 16, 72, 16); d->drawLine(46, 10, 82, 40); d->drawLine(82, 10, 46, 40); }
        d->drawUTF8((128 - d->getUTF8Width(state.osdText.c_str())) / 2, 57, state.osdText.c_str());
      } else if (state.osdType == 4) {
        d->drawDisc(64, 22, 10); d->drawBox(52, 22, 25, 12); d->drawHLine(48, 35, 33); d->drawDisc(64, 38, 3);
        if (!cfg.alarmEnabled) { d->drawLine(46, 10, 82, 40); d->drawLine(82, 10, 46, 40); }
        d->drawUTF8((128 - d->getUTF8Width(state.osdText.c_str())) / 2, 57, state.osdText.c_str());
      } else if (state.osdType == 3) {
        d->drawRFrame(14, 16, 100, 18, 3); d->drawBox(17, 19, (cfg.internalOledBrightness * 94) / 255, 12);
        d->drawUTF8((128 - d->getUTF8Width(state.osdText.c_str())) / 2, 54, state.osdText.c_str());
      } else if (state.osdType == 9) {
        d->drawHLine(50, 10, 28); d->drawHLine(50, 40, 28); d->drawLine(52, 11, 76, 39); d->drawLine(76, 11, 52, 39);
        d->drawUTF8((128 - d->getUTF8Width(state.osdText.c_str())) / 2, 57, state.osdText.c_str());
      } else if (state.osdType == 10) { d->setFont(u8g2_font_logisoso28_tr); d->drawStr(54, 44, cfg.manualCarousel ? "P" : "A"); }
      else if (state.osdType == 5) { d->setFont(u8g2_font_5x7_t_cyrillic); d->drawUTF8(6, 16, "1:Сл 2:Скан 3:Ярк 4:Буд"); d->drawUTF8(6, 30, "5:Спр 6:2.4G 7:Пог 8:Инв"); d->drawUTF8(6, 44, "9:Таймер 10:Режим А/Р"); }
      else { d->drawUTF8((128 - d->getUTF8Width(state.osdText.c_str())) / 2, 36, state.osdText.c_str()); }
    }
    if (cfg.invertDisplay) { uint8_t* b = d->getBufferPtr(); for (int i = 0; i < 1024; i++) b[i] ^= 0xFF; }
    d->sendBuffer();
  };
  bool hasOvl = state.menuOpen || (millis() < state.osdUntil) || (state.volOsdUntilMs > millis());
  if (extU8g2 != nullptr || (intOled != nullptr && cfg.internalOledEnabled)) {
    if (i2cMutex == nullptr || xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(25)) == pdTRUE) {
      if (extU8g2 != nullptr) { if (!hasOvl) renderSlideU8g2(extU8g2, activeSlide); drawOverlayU8g2(extU8g2); }
      if (intOled != nullptr && cfg.internalOledEnabled) {
        bool oledAwake = !state.oledManualSleep && ((cfg.intOledSleepMode == 0) || (cfg.intOledSleepMode == 1 && (millis() < state.intOledWakeUntilMs || hasOvl)));
        static int lastOledAwake = -1;
        int curAwake = oledAwake ? 1 : 0;
        if (lastOledAwake != curAwake) { lastOledAwake = curAwake; intOled->setPowerSave(oledAwake ? 0 : 1); }
        if (oledAwake) {
          if (cfg.internalOledMirror || (extU8g2 == nullptr && extTft == nullptr && cfg.extDispBus == 0)) { if (!hasOvl) renderSlideU8g2(intOled, activeSlide); drawOverlayU8g2(intOled); }
          else {
            if (!hasOvl) {
              intOled->clearBuffer(); intOled->setFont(u8g2_font_5x7_tr);
              intOled->drawStr(0, 7, ("IP:" + state.ipAddress).c_str());
              intOled->drawStr(0, 16, ("ID:" + getOwnNodeId() + " " + String(cfg.nodeShortName)).c_str());
              intOled->setFont(u8g2_font_7x14B_tr); intOled->drawStr(0, 31, formatTimeHMS(getActiveLocalTime()).c_str());
              intOled->setFont(u8g2_font_5x7_tr);
              intOled->drawStr(0, 44, ("BAT:" + (state.batPct >= 0 ? String(state.batPct) + "%" : "--") + " SAT:" + String(state.gpsSats)).c_str());
              if (strlen(cfg.wifiSsid) == 0) intOled->drawStr(0, 56, "USB: wifi SSID PASS");
              else intOled->drawStr(0, 56, ("L:" + String(state.loraRxCount) + "/" + String(state.loraTxCount) + (state.mqttConnected ? " MQ" : "")).c_str());
              drawRightStatusBar(intOled);
            }
            drawOverlayU8g2(intOled);
          }
        }
      }
      if (i2cMutex != nullptr) xSemaphoreGive(i2cMutex);
    }
  }
  if (cfg.extDispBus == 3) {
    static unsigned long lastUartFrameMs = 0;
    if (millis() - lastUartFrameMs >= 200UL) {
      lastUartFrameMs = millis();
      Serial2.printf("{\"crop\":[%u,%u,%u,%u],\"sl\":%d,\"eye\":[%.1f,%.1f,%.1f],\"t\":\"%s\"}\n",
        cfg.tftCropX, cfg.tftCropY, cfg.tftCropW, cfg.tftCropH, (int)activeSlide.type, eyeCurX, eyeCurY, eyeCurH, formatTimeHMS(getActiveLocalTime()).c_str());
    }
  }
  if (extTft != nullptr) {
    static SlideType lastTftSlide = (SlideType)255; static bool lastTftOvl = false; static uint32_t lastCropSig = 0xFFFFFFFFUL;
    int mw = extTft->width(), mh = extTft->height();
    int vx = min((int)cfg.tftCropX, mw - 20), vy = min((int)cfg.tftCropY, mh - 20);
    int vw = (cfg.tftCropW > 0) ? min((int)cfg.tftCropW, mw - vx) : (mw - vx);
    int vh = (cfg.tftCropH > 0) ? min((int)cfg.tftCropH, mh - vy) : (mh - vy);
    float zm = constrain((int)cfg.tftZoomPct, 30, 200) / 100.0f;
    uint32_t cSig = ((uint32_t)vx << 24) ^ ((uint32_t)vy << 16) ^ ((uint32_t)vw << 8) ^ (uint32_t)vh;
    time_t loc = getActiveLocalTime(); int hr = 12; if (loc > 0) { struct tm ti; gmtime_r(&loc, &ti); hr = ti.tm_hour; }
    uint16_t cCyan = (hr >= 23 || hr < 6) ? 0x04B5 : 0x07FF, cBg = 0x0042, cRed = 0xF945, cAmb = 0xFCC0, cWht = 0xFFFF;
    if (cfg.invertDisplay) { cBg = 0xFFFF; cWht = 0x0000; cCyan = 0x001F; }
    if (lastTftSlide != activeSlide.type || lastTftOvl != hasOvl || lastCropSig != cSig) {
      lastTftSlide = activeSlide.type; lastTftOvl = hasOvl; lastCropSig = cSig;
      extTft->fillScreen(0x0000); extTft->fillRect(vx, vy, vw, vh, cBg);
    }
    extTft->setTextWrap(false);
    if (hasOvl) { extTft->drawRoundRect(vx + 6, vy + 6, vw - 12, vh - 12, 6, cCyan); extTft->setTextColor(cWht, cBg); extTft->setTextSize(2); extTft->setCursor(vx + 14, vy + vh / 2 - 8); extTft->print(state.menuOpen ? "MENU" : "MODE OK"); }
    else if (activeSlide.type == SLIDE_FACE) {
      int ew = max(8, (int)(vw * 0.22f * zm)), eh = max(4, (int)(eyeCurH * (vh / 64.0f) * zm));
      int maxOx = max(0, (vw / 2) - ew - 6), maxOy = max(0, (vh / 2) - eh / 2 - 6);
      int ox = constrain((int)(eyeCurX * (vw / 128.0f)), -maxOx, maxOx), oy = constrain((int)(eyeCurY * (vh / 64.0f)), -maxOy, maxOy);
      extTft->fillRect(vx + 3, vy + 3, vw - 6, vh - 6, cBg);
      extTft->fillRoundRect(vx + vw / 4 - ew / 2 + ox, vy + vh / 2 - eh / 2 + oy, ew, eh, 6, cCyan);
      extTft->fillRoundRect(vx + (vw * 3) / 4 - ew / 2 + ox, vy + vh / 2 - eh / 2 + oy, ew, eh, 6, cCyan);
    }
    else if (activeSlide.type == SLIDE_ANALOG_CLOCK) {
      int cx = vx + vw / 2, cy = vy + vh / 2, r = min(vw, vh) / 2 - 4;
      uint8_t sk = cfg.analogSkin;
      uint16_t dialBg = (sk == 1) ? 0x014B : ((sk == 2 || sk == 3) ? 0x0000 : cBg);
      extTft->fillRect(vx + 2, vy + 2, vw - 4, vh - 4, dialBg);
      struct tm ti; if (loc > 0) gmtime_r(&loc, &ti); else { memset(&ti, 0, sizeof(ti)); ti.tm_hour = 10; ti.tm_min = 10; ti.tm_sec = 30; ti.tm_mday = 23; ti.tm_mon = 11; ti.tm_year = 126; ti.tm_wday = 3; }
      fs::FS* fsDial = getFlashFs();
      if (sk == 4 && fsDial && fsDial->exists("/faces/dial_bg.bin")) {
        File bf = fsDial->open("/faces/dial_bg.bin", FILE_READ);
        if (bf && bf.size() >= 11520) {
          static uint8_t rgb332Bg[11520]; bf.read(rgb332Bg, 11520);
          int pw = max(1, vw / 120), ph = max(1, vh / 96);
          for (int y = 0; y < 96; y++) for (int x = 0; x < 120; x++) {
            uint8_t c8 = rgb332Bg[y * 120 + x];
            uint16_t c16 = ((c8 & 0xE0) << 8) | ((c8 & 0x1C) << 6) | ((c8 & 0x03) << 3);
            extTft->fillRect(vx + x * pw, vy + y * ph, pw, ph, c16);
          }
        }
        if (bf) bf.close();
      } else if (sk == 1) { // Скин 1: Дайвер Синий (безель 15/30/45 + треугольник 12 + цифры 12/6/9)
        extTft->fillCircle(cx, cy, r, 0x0212);
        extTft->fillCircle(cx, cy, r - 18, 0x0108);
        extTft->drawCircle(cx, cy, r, 0x7BEF); extTft->drawCircle(cx, cy, r - 18, 0x7BEF);
        extTft->fillTriangle(cx, cy - r + 14, cx - 5, cy - r + 4, cx + 5, cy - r + 4, cWht);
        extTft->setTextColor(cWht, 0x0212); extTft->setTextSize(1);
        extTft->setCursor(cx + r - 15, cy - 3); extTft->print("15");
        extTft->setCursor(cx - 5, cy + r - 12); extTft->print("30");
        extTft->setCursor(cx - r + 5, cy - 3); extTft->print("45");
        extTft->setTextColor(cWht, 0x0108); extTft->setTextSize(2);
        extTft->setCursor(cx - 11, cy - r + 24); extTft->print("12");
        extTft->setCursor(cx - 5, cy + r - 36); extTft->print("6");
        extTft->setCursor(cx - r + 24, cy - 7); extTft->print("9");
      } else if (sk == 2) { // Скин 2: Тактический (суб-циферблаты погоды/даты/АКБ)
        extTft->drawCircle(cx, cy, r, cCyan);
        extTft->drawCircle(cx - r / 2, cy, r / 3, 0x39E7);
        extTft->drawCircle(cx, cy + r / 2, r / 3, 0x39E7);
        extTft->drawCircle(cx + r / 2, cy, r / 3, cCyan);
        extTft->setTextColor(cCyan, 0x0000); extTft->setTextSize(1);
        extTft->setCursor(cx - r / 2 - 12, cy - 3); extTft->print(fmtTemp(state.netTemp));
        extTft->setCursor(cx + r / 2 - 10, cy - 3); extTft->print(state.batPct >= 0 ? (String(state.batPct) + "%") : "AC");
      } else if (sk == 3) { // Скин 3: Дуговой + крупные цифровые часы и ГГГГ.МММ.ДД.ДН
        extTft->drawCircle(cx, cy, r, 0x07E0); extTft->drawCircle(cx, cy, r - 2, cRed);
        extTft->setTextColor(cWht, 0x0000); extTft->setTextSize(3);
        String hmS = formatTimeHM(loc);
        extTft->setCursor(cx - 44, cy - 12); extTft->print(hmS);
        extTft->setTextColor(cCyan, 0x0000); extTft->setTextSize(1);
        String dtS = fmtAnalogSlot(1, ti);
        extTft->setCursor(cx - 32, cy + 18); extTft->print(dtS);
      } else {
        if (cfg.analogShape == 1) extTft->drawRect(cx - r, cy - r, r * 2, r * 2, cCyan); else extTft->drawCircle(cx, cy, r, cCyan);
      }
      // Отрисовка выбранных слотов (дата / погода / АКБ) вокруг центра или по углам
      auto drawTftSlot = [&](int sx, int sy, const String &txt) {
        if (txt.length() == 0) return;
        extTft->setTextColor(cWht, dialBg); extTft->setTextSize(1);
        extTft->setCursor(constrain(sx - (int)txt.length() * 3, vx + 4, vx + vw - 48), constrain(sy, vy + 4, vy + vh - 12));
        extTft->print(txt);
      };
      int offY = (sk == 1) ? (r / 2 + 4) : (r / 2);
      drawTftSlot(cx, cy - offY, fmtAnalogSlot(cfg.analogTopFmt, ti));
      drawTftSlot(cx, cy + offY - 6, fmtAnalogSlot(cfg.analogBotFmt, ti));
      int xL = (cfg.analogBoxPos == 1 && vw > vh + 20) ? (vx + 22) : (cx - r / 2);
      int xR = (cfg.analogBoxPos == 1 && vw > vh + 20) ? (vx + vw - 22) : (cx + r / 2);
      drawTftSlot(xL, cy - 3, fmtAnalogSlot(cfg.analogLeftFmt, ti));
      drawTftSlot(xR, cy - 3, fmtAnalogSlot(cfg.analogRightFmt, ti));
      if (sk != 3) {
        float ha = ((ti.tm_hour % 12) + ti.tm_min / 60.0f) * 0.523599f, ma = (ti.tm_min + ti.tm_sec / 60.0f) * 0.10472f, sa = ti.tm_sec * 0.10472f;
        int hx = cx + (int)lroundf(sinf(ha) * r * 0.52f), hy = cy - (int)lroundf(cosf(ha) * r * 0.52f);
        int mx = cx + (int)lroundf(sinf(ma) * r * 0.78f), my = cy - (int)lroundf(cosf(ma) * r * 0.78f);
        uint16_t hCol = (sk == 1) ? cWht : cAmb, mCol = (sk == 1) ? cWht : cCyan;
        extTft->drawLine(cx, cy, hx, hy, hCol); extTft->drawLine(cx + 1, cy, hx + 1, hy, hCol); extTft->drawLine(cx, cy + 1, hx, hy + 1, hCol);
        extTft->drawLine(cx, cy, mx, my, mCol); extTft->drawLine(cx + 1, cy, mx + 1, my, mCol);
        if (cfg.analogSecHand) extTft->drawLine(cx, cy, cx + (int)lroundf(sinf(sa) * r * 0.85f), cy - (int)lroundf(cosf(sa) * r * 0.85f), cRed);
        extTft->fillCircle(cx, cy, 4, dialBg); extTft->drawCircle(cx, cy, 4, cWht);
        if ((millis() / 500UL) % 2 == 0) extTft->fillCircle(cx, cy, 1, cAmb);
      }
    }

    else if (activeSlide.type == SLIDE_MATRIX_STATUS) {
      extTft->fillRect(vx + 2, vy + 2, vw - 4, vh - 4, cBg);
      bool act[12] = {(cfg.loraEnabled && state.loraDebug.indexOf("OK") >= 0), (cfg.radio24Mode == 1 || WiFi.status() == WL_CONNECTED), state.mqttConnected, state.gpsHasFix, (state.batCharging || state.batPct >= 0), (state.netTimeSynced || state.gpsEpoch > 0 || state.loraEpoch > 0), (state.pcOnline && state.runtimeAiName.length() > 0), (cfg.i2sBclkPin > 0 && cfg.i2sBclkPin != 255), cfg.alarmEnabled, state.timerRunning, !isnan(state.homeTemp), (state.relay1State || state.relay2State)};
      int cw = (vw - 16) / 4, ch = (vh - 26) / 3;
      for (int i = 0; i < 12; i++) { int bx = vx + 4 + (i % 4) * (cw + 2), by = vy + 4 + (i / 4) * (ch + 2); if (act[i]) extTft->fillRoundRect(bx, by, cw, ch, 3, (i == 4 && state.batCharging) ? cAmb : cCyan); else extTft->drawRoundRect(bx, by, cw, ch, 3, 0x4208); }
    }
    else if (activeSlide.type == SLIDE_RADAR || activeSlide.type == SLIDE_MAP) {
      bool isRad = (activeSlide.type == SLIDE_RADAR);
      int cx = vx + vw / 2, cy = vy + vh / 2 + 4, r = min(vw, vh) / 2 - 12;
      extTft->fillRect(vx + 2, vy + 2, vw - 4, vh - 4, isRad ? cBg : 0x0922);
      float hdRad = state.headingValid ? (-state.curHeadingDeg * 0.0174533f) : 0.0f;
      float cosH = cosf(hdRad), sinH = sinf(hdRad);
      fs::FS* fsMap = getFlashFs();
      if (isRad) {
        if (cfg.radarMapBg && fsMap && fsMap->exists("/maps/tile.bin")) {
          File mf = fsMap->open("/maps/tile.bin", FILE_READ);
          if (mf && mf.size() >= 3626) {
            mf.seek(682); static uint8_t rgb332[2944]; mf.read(rgb332, 2944);
            int pw = max(1, (vw - 8) / 64), ph = max(1, (vh - 18) / 46);
            for (int y = 0; y < 46; y++) for (int x = 0; x < 64; x++) {
              uint8_t c8 = rgb332[y * 64 + x];
              uint16_t c16 = (((c8 & 0xE0) >> 1) << 8) | (((c8 & 0x1C) >> 1) << 6) | ((c8 & 0x03) << 2);
              extTft->fillRect(vx + 4 + x * pw, vy + 14 + y * ph, pw, ph, c16);
            }
          }
          if (mf) mf.close();
        }
        extTft->drawCircle(cx, cy, r, cCyan); extTft->drawCircle(cx, cy, r / 2, 0x2965);
        const char* dirs[4] = {"N", "E", "S", "W"};
        for (int i = 0; i < 4; i++) { float a = hdRad + i * 1.570796f; extTft->setTextColor(cCyan, cBg); extTft->setTextSize(1); extTft->setCursor(cx + (int)lroundf(sinf(a) * (r - 8)) - 2, cy - (int)lroundf(cosf(a) * (r - 8)) - 3); extTft->print(dirs[i]); }
      } else {
        if (fsMap && fsMap->exists("/maps/tile.bin")) {
          File mf = fsMap->open("/maps/tile.bin", FILE_READ);
          if (mf && mf.size() >= 3626) {
            mf.seek(682); static uint8_t rgb332[2944]; mf.read(rgb332, 2944);
            int pw = max(1, (vw - 8) / 64), ph = max(1, (vh - 18) / 46);
            for (int y = 0; y < 46; y++) for (int x = 0; x < 64; x++) {
              uint8_t c8 = rgb332[y * 64 + x];
              uint16_t c16 = ((c8 & 0xE0) << 8) | ((c8 & 0x1C) << 6) | ((c8 & 0x03) << 3);
              extTft->fillRect(vx + 4 + x * pw, vy + 14 + y * ph, pw, ph, c16);
            }
          }
          if (mf) mf.close();
        }
        extTft->setTextColor(0x87F0, 0x0922); extTft->setTextSize(1); extTft->setCursor(vx + 5, vy + 4);
        extTft->printf("%s:%.6f|%.6f", state.gpsHasFix ? "GPS" : "FIX", state.curLat, state.curLon);
      }
      float scM = isRad ? (float)max((uint16_t)100, cfg.radarScaleM) : ((cfg.mapSnapScaleM > 50) ? (float)cfg.mapSnapScaleM : (float)max((uint16_t)100, cfg.radarScaleM));
      for (const auto &n : state.loraNodes) {
        if (fabs(n.lat) < 0.1 && fabs(n.lon) < 0.1) continue;
        float dyM = (float)((n.lat - state.curLat) * 111320.0), dxM = (float)((n.lon - state.curLon) * 111320.0 * cos(state.curLat * 0.0174533));
        float rx = dxM * cosH - dyM * sinH, ry = dxM * sinH + dyM * cosH;
        float dist = sqrtf(rx * rx + ry * ry), ang = atan2f(rx, ry);
        float rr = isRad ? min((float)r, (dist / scM) * (float)r) : ((dist / scM) * (float)r);
        int px = cx + (int)lroundf(sinf(ang) * rr), py = cy - (int)lroundf(cosf(ang) * rr);
        if (px > vx + 4 && px < vx + vw - 16 && py > vy + 14 && py < vy + vh - 8) {
          uint16_t nc = (n.via == "LoRa") ? 0x07E0 : cAmb;
          if (!isRad) extTft->drawLine(cx, cy, px, py, 0x39E7);
          extTft->fillCircle(px, py, 3, nc); extTft->setTextColor(cWht, isRad ? cBg : 0x0922); extTft->setTextSize(1);
          String nm = (n.aliasName.length() > 0) ? n.aliasName : n.shortName; extTft->setCursor(px + 4, py - 3); extTft->print(nm.substring(0, 4));
        }
      }
      extTft->fillRect(cx - 5, cy - 1, 11, 3, 0x0000); extTft->fillRect(cx - 1, cy - 5, 3, 11, 0x0000);
      extTft->drawFastHLine(cx - 4, cy, 9, cRed); extTft->drawFastVLine(cx, cy - 4, 9, cRed);
      extTft->setTextColor(cAmb, isRad ? cBg : 0x0922); extTft->setTextSize(1); extTft->setCursor(vx + 5, vy + vh - 10);
      extTft->print((scM >= 1000.0f) ? (String((int)(scM / 1000.0f)) + "km") : (String((int)scM) + "m"));
    }

    else if (activeSlide.type == SLIDE_WIFI) {
      extTft->fillRect(vx + 2, vy + 2, vw - 4, vh - 4, cBg);
      unsigned long cSec = (state.net24ConnStartMs > 0) ? ((millis() - state.net24ConnStartMs) / 1000UL) : 0;
      char dB[16]; if (cSec < 3600UL) snprintf(dB, sizeof(dB), "%02lu:%02lus", cSec / 60UL, cSec % 60UL); else snprintf(dB, sizeof(dB), "%02lu:%02luh", cSec / 3600UL, (cSec % 3600UL) / 60UL);
      bool isAp = (WiFi.getMode() & WIFI_AP) && (WiFi.status() != WL_CONNECTED), isSt = (WiFi.status() == WL_CONNECTED);
      extTft->setTextColor(cCyan, cBg); extTft->setTextSize(2); extTft->setCursor(vx + 6, vy + 6);
      extTft->print(cfg.radio24Mode == 1 ? (state.bleClientConnected ? "BLE: CONN" : "BLE: WAIT") : (isAp ? "WI-FI: AP" : (isSt ? "WI-FI: ON" : "WI-FI: ...")));
      extTft->setCursor(vx + vw - 66, vy + 6); extTft->print(formatTimeHM(loc));
      extTft->setTextColor(cWht, cBg); extTft->setCursor(vx + 6, vy + 32);
      extTft->print((cfg.radio24Mode == 1 ? "RSSI:-- " : ("RSSI:" + String(isSt ? WiFi.RSSI() : 0) + " ")) + String(dB));
      extTft->setCursor(vx + 6, vy + 56);
      extTft->print(cfg.radio24Mode == 1 ? ("TO:" + state.blePeerName) : ("IP:" + (isAp ? WiFi.softAPIP().toString() : state.ipAddress)));
      extTft->setCursor(vx + 6, vy + 80);
      extTft->print(cfg.radio24Mode == 1 ? ("MAC:" + String((uint32_t)ESP.getEfuseMac(), HEX)) : ("SSID:" + (isAp ? String(cfg.apSsid) : WiFi.SSID())));
    }
    else if (activeSlide.type == SLIDE_BATTERY) {
      extTft->fillRect(vx + 2, vy + 2, vw - 4, vh - 4, cBg);
      bool extPwr = (state.usbPresent || state.batCharging || state.solarPct > 10);
      extTft->setTextColor(extPwr ? cAmb : cCyan, cBg); extTft->setTextSize(2); extTft->setCursor(vx + 6, vy + 6);
      extTft->print(extPwr ? (state.batPct >= 100 ? "AC 100%" : "CHARGING") : "BATTERY");
      extTft->setCursor(vx + vw - 66, vy + 6); extTft->print(formatTimeHM(loc));
      extTft->drawRect(vx + 6, vy + 32, 46, 20, cWht); extTft->fillRect(vx + 52, vy + 37, 4, 10, cWht);
      int bars = (state.batPct >= 0) ? constrain((state.batPct * 7 + 50) / 100, 0, 7) : 0;
      for (int b = 0; b < bars; b++) extTft->fillRect(vx + 9 + b * 6, vy + 35, 4, 14, extPwr ? cAmb : 0x07E0);
      extTft->setTextColor(cWht, cBg); extTft->setCursor(vx + 62, vy + 34);
      extTft->print(state.batPct >= 0 ? (String(state.batPct) + "% " + String(state.batVolts, 2) + "V") : (extPwr ? "USB 5.0V" : "NO BAT"));
      unsigned long sec = extPwr ? ((state.batChgStartMs > 0) ? (millis() - state.batChgStartMs) / 1000UL : 0) : ((state.batDischStartMs > 0) ? (millis() - state.batDischStartMs) / 1000UL : 0);
      char dB[16]; if (sec < 3600UL) snprintf(dB, sizeof(dB), "%02lu:%02lus", sec / 60UL, sec % 60UL); else snprintf(dB, sizeof(dB), "%02lu:%02luh", sec / 3600UL, (sec % 3600UL) / 60UL);
      extTft->setCursor(vx + 6, vy + 62); extTft->print((extPwr ? "PWR: " : "BAT: ") + String(dB));
    }
    else if (activeSlide.type == SLIDE_NODES_LIST) {
      extTft->fillRect(vx + 2, vy + 2, vw - 4, vh - 4, cBg);
      extTft->setTextColor(cCyan, cBg); extTft->setTextSize(2); extTft->setCursor(vx + 6, vy + 6); extTft->print("NODES");
      extTft->setCursor(vx + vw - 66, vy + 6); extTft->print(formatTimeHM(loc));
      extTft->drawFastHLine(vx + 4, vy + 25, vw - 8, cCyan); extTft->drawFastVLine(vx + vw / 2, vy + 26, vh - 30, cCyan);
      bool showBars = ((millis() - lastSlideSwitchMs) >= (currentSlideDurationMs / 2UL));
      int colW = vw / 2 - 8;
      for (int k = 0; k < 6 && k < (int)state.loraNodes.size(); k++) {
        const auto &nd = state.loraNodes[k]; int cx = vx + 6 + (k / 3) * (vw / 2), cy = vy + 32 + (k % 3) * 26;
        extTft->setTextColor(cWht, cBg); extTft->setCursor(cx, cy); extTft->print(nd.shortName.substring(0, 4));
        unsigned long ago = nd.lastSeen > 0 ? (millis() - nd.lastSeen) / 1000UL : 999999UL;
        if (showBars && nd.lastSeen > 0 && ago <= 10800UL) {
          int bars = (nd.snr >= 5.0f && nd.rssi > -95) ? 4 : (nd.snr >= 0.0f ? 3 : 2);
          for (int b = 0; b < 4; b++) { int bh = 4 + b * 3; if (b < bars) extTft->fillRect(cx + colW - 22 + b * 5, cy + 14 - bh, 4, bh, 0x07E0); else extTft->drawRect(cx + colW - 22 + b * 5, cy + 14 - bh, 4, bh, cWht); }
        } else { extTft->setTextColor(cAmb, cBg); extTft->setCursor(cx + colW - 36, cy); extTft->print(ago < 60 ? "<1m" : (ago < 3600 ? String(ago / 60) + "m" : String(ago / 3600) + "h")); }
      }
    }
    else if (activeSlide.type == SLIDE_LORA_INFO) {
      extTft->fillRect(vx + 2, vy + 2, vw - 4, vh - 4, cBg);
      int onC = 0; for (const auto &nd : state.loraNodes) if (nd.lastSeen > 0 && (millis() - nd.lastSeen) <= 10800000UL) onC++;
      extTft->setTextColor(cCyan, cBg); extTft->setTextSize(2); extTft->setCursor(vx + 6, vy + 6); extTft->print("@" + String(onC) + "/" + String(state.loraNodes.size()));
      extTft->setCursor(vx + vw - 66, vy + 6); extTft->print(formatTimeHM(loc));
      extTft->drawFastHLine(vx + 4, vy + 25, vw - 8, cCyan);
      extTft->setTextColor(cAmb, cBg); extTft->setCursor(vx + 8, vy + 30); extTft->print(String(cfg.nodeLongName) + " (" + String(cfg.nodeShortName) + ")");
      extTft->setTextColor(cWht, cBg); extTft->setCursor(vx + 8, vy + 52); extTft->print(String(cfg.loraFreq + cfg.loraFreqOffset, 3) + " S" + String(cfg.loraChanNum) + "/H" + String(cfg.loraHopLimit));
      int barW = vw - 66; extTft->drawRect(vx + 8, vy + 78, barW, 14, cWht);
      extTft->fillRect(vx + 10, vy + 80, constrain((barW - 4) * state.loraAirUtilPct / 100, 0, barW - 4), 10, 0x07E0);
      extTft->setCursor(vx + barW + 14, vy + 77); extTft->print(String(state.loraAirUtilPct) + "%");
    }
    else if (activeSlide.type == SLIDE_ALARM) { extTft->setTextColor(cAmb, cBg); extTft->setTextSize(2); extTft->setCursor(vx + 10, vy + 8); extTft->print("ALARM"); char ab[8]; snprintf(ab, sizeof(ab), "%02u:%02u", cfg.alarmHour, cfg.alarmMin); extTft->setTextColor(cWht, cBg); extTft->setTextSize(3); extTft->setCursor(vx + 10, vy + 36); extTft->print(ab); }
    else if (activeSlide.type == SLIDE_TIMER) { long remMs = (state.timerEndMs > millis()) ? (long)(state.timerEndMs - millis()) : 0L; uint32_t totSec = (uint32_t)(remMs / 1000L); extTft->setTextColor(cAmb, cBg); extTft->setTextSize(2); extTft->setCursor(vx + 10, vy + 8); extTft->print("TIMER"); extTft->setTextColor((totSec < 10) ? cRed : cWht, cBg); extTft->setTextSize(3); extTft->setCursor(vx + 10, vy + 36); extTft->print(String(totSec) + "s"); }
    else { extTft->setTextColor(cCyan, cBg); extTft->setTextSize(2); extTft->setCursor(vx + 8, vy + 10); extTft->print(formatTimeHMS(loc)); extTft->setTextColor(cWht, cBg); extTft->setCursor(vx + 8, vy + 38); extTft->print("IN:" + fmtTemp(state.homeTemp)); extTft->setCursor(vx + 8, vy + 64); extTft->print("OUT:" + fmtTemp(state.netTemp)); }
  }
}
#endif

