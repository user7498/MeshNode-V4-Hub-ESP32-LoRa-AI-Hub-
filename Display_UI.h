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
#include "NTP_Clock.h"
extern SemaphoreHandle_t i2cMutex;
enum SlideType {
  SLIDE_FACE = 0, SLIDE_STATUS, SLIDE_CLOCK, SLIDE_ALARM, SLIDE_TIMER,
  SLIDE_NTP, SLIDE_HOME, SLIDE_NET, SLIDE_LORA, SLIDE_CHAT, SLIDE_CALENDAR, SLIDE_LAUNCHER,
  SLIDE_TRANS_DOWN, SLIDE_TRANS_UP, SLIDE_TRANS_CLOCK_IN, SLIDE_TRANS_CLOCK_OUT,
  SLIDE_TRANS_ALARM_IN, SLIDE_TRANS_ALARM_OUT, SLIDE_TRANS_TIMER_IN, SLIDE_TRANS_TIMER_OUT,
  SLIDE_TRANS_CAL_IN, SLIDE_TRANS_CAL_OUT, SLIDE_TRANS_LNC_IN, SLIDE_TRANS_LNC_OUT,
  SLIDE_TRANS_MTX_IN, SLIDE_TRANS_MTX_OUT, SLIDE_TRANS_CHAT_IN, SLIDE_TRANS_CHAT_OUT
};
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
  return (t == SLIDE_FACE || t == SLIDE_STATUS || t == SLIDE_CLOCK ||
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
  if (cfg.clockScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_CLOCK_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_CLOCK, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_CLOCK_OUT, -1, 0});
  }
  if (cfg.calScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_CAL_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_CALENDAR, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_CAL_OUT, -1, 0});
  }
  if (cfg.ntpScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_MTX_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_NTP, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_MTX_OUT, -1, 0});
  }
  if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_MTX_IN, -1, 1}); }
  if (cfg.sensorBaroModel > 0 || cfg.sensorHumModel > 0 || cfg.sensorDs18Pin > 0 || cfg.sensorLightModel > 0 || cfg.sensorWindModel > 0 || cfg.sensorLiqModel > 0) {
    carouselDeck.push_back({SLIDE_HOME, -1, 0});
  }
  carouselDeck.push_back({SLIDE_NET, -1, 0});
  for (size_t i = 0; i < state.loraNodes.size(); i++) {
    if (state.loraNodes.at(i).selectedForScreen) carouselDeck.push_back({SLIDE_LORA, (int)i, 0});
  }
  if (hasFace) carouselDeck.push_back({SLIDE_TRANS_MTX_OUT, -1, 1});
  if (cfg.chatScreenEnabled) {
    if (hasFace) { carouselDeck.push_back({SLIDE_FACE, -1, 0}); carouselDeck.push_back({SLIDE_TRANS_CHAT_IN, -1, 0}); }
    carouselDeck.push_back({SLIDE_CHAT, -1, 0});
    if (hasFace) carouselDeck.push_back({SLIDE_TRANS_CHAT_OUT, -1, 0});
  }
  if (carouselDeck.empty()) carouselDeck.push_back({SLIDE_FACE, -1, 0});
  if (currentSlideIndex >= (int)carouselDeck.size()) currentSlideIndex = 0;
}
String curSysMsgLine1 = "Я В НОРМЕ", curSysMsgLine2 = "";
static int curSysMsgIcon = 0, curDiagNodeType = -1;
static bool curDiagNodeOk = true;
void pickNextSystemMessage() {
  curDiagNodeType = -1; curDiagNodeOk = true; state.diagLedTarget = -1; state.diagLedIsErr = false;
  curSysMsgLine2 = ""; curSysMsgIcon = 0;
  int roll = random(0, 14);
  if (roll == 0) {
    String base = (state.facePhraseRuntime.length() > 0) ? state.facePhraseRuntime : String(cfg.mascotPhrase);
    base.trim(); curSysMsgLine1 = (base.length() > 0) ? base : "Я В НОРМЕ";
  } else if (roll == 1) {
    bool boxOk = (cfg.loraEnabled ? (state.loraDebug.indexOf("OK") >= 0) : true) && (state.netTimeSynced || state.gpsEpoch > 0);
    curSysMsgLine1 = boxOk ? "Я в норме" : "Я не в норме"; curSysMsgLine2 = boxOk ? "Станция ОК" : "Есть сбой узла";
  } else if (roll == 2) {
    bool weOk = (!cfg.aiGatewayEnabled) || (state.pcOnline && state.runtimeAiName.length() > 0);
    curSysMsgLine1 = weOk ? "Мы в норме" : "Мы не в норме"; curSysMsgLine2 = weOk ? "ПК и ИИ на связи" : "Нет связи с ИИ";
  } else if (roll == 3 && state.unreadMeshMsg) {
    curSysMsgLine1 = "Новое сообщение"; curSysMsgLine2 = "LoRa / MQTT чат";
  } else if (roll == 4 && state.timerRunning && state.timerRemainingSec > 0) {
    char tb[SZ_32]; snprintf(tb, sizeof(tb), "%02u:%02u", state.timerRemainingSec / 60, state.timerRemainingSec % 60);
    curSysMsgLine1 = "Таймер активен"; curSysMsgLine2 = String(tb);
  } else if (roll == 5 && cfg.alarmEnabled) {
    char ab[SZ_32]; snprintf(ab, sizeof(ab), "%02u:%02u", cfg.alarmHour, cfg.alarmMin);
    curSysMsgLine1 = "Будильник"; curSysMsgLine2 = String(ab);
  } else if (roll == 6 && state.pressTrend != 0) {
    curSysMsgLine1 = (state.pressTrend == 1) ? "Давление выросло" : "Давление упало";
    curSysMsgIcon = (state.pressTrend == 1) ? 1 : 2;
  } else {
    int diagPick = random(0, 8); curDiagNodeType = diagPick;
    if (diagPick == 0) { curSysMsgLine1 = (cfg.radio24Mode == 1) ? "Канал BLE" : "Сеть Wi-Fi"; curDiagNodeOk = (cfg.radio24Mode == 1) || (WiFi.status() == WL_CONNECTED); state.diagLedTarget = 0; }
    else if (diagPick == 1) { curSysMsgLine1 = "Модуль GPS"; curDiagNodeOk = (!cfg.gpsEnabled) || state.gpsHasFix; state.diagLedTarget = 1; }
    else if (diagPick == 2) { curSysMsgLine1 = "Время NTP"; curDiagNodeOk = (state.netTimeSynced || state.gpsEpoch > 0); state.diagLedTarget = 2; }
    else if (diagPick == 3) { curSysMsgLine1 = "Радио LoRa"; curDiagNodeOk = (!cfg.loraEnabled) || (state.loraDebug.indexOf("OK") >= 0); state.diagLedTarget = 3; }
    else if (diagPick == 4) { curSysMsgLine1 = "Брокер MQTT"; curDiagNodeOk = (!cfg.mqttEnabled) || state.mqttConnected; state.diagLedTarget = 4; }
    else if (diagPick == 5) { curSysMsgLine1 = "Телеметрия"; curDiagNodeOk = !isnan(state.homeTemp); state.diagLedTarget = 5; }
    else if (diagPick == 6) { curSysMsgLine1 = "Шлюз ПК"; curDiagNodeOk = (!cfg.aiGatewayEnabled) || state.pcOnline; state.diagLedTarget = 6; }
    else { curSysMsgLine1 = "ИИ База"; curDiagNodeOk = (!cfg.aiGatewayEnabled) || (state.runtimeAiName.length() > 0); state.diagLedTarget = 7; }
    curSysMsgLine2 = curDiagNodeOk ? "В норме" : "Не в норме";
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
  if (cur.type == SLIDE_NTP || cur.type == SLIDE_HOME || cur.type == SLIDE_NET || cur.type == SLIDE_LORA) { lastSolidType = cur.type; lastSolidNode = cur.loraNodeIdx; }
  if (cur.type == SLIDE_NTP) ntpSlideVisitCnt++;
  unsigned long baseDur = (cfg.carouselSec == 0) ? random(3000, 15001) : ((unsigned long)cfg.carouselSec * 1000UL);
  if (cur.type == SLIDE_STATUS) { currentSlideDurationMs = baseDur; pickNextSystemMessage(); }
  else if (cur.type == SLIDE_TRANS_DOWN || cur.type == SLIDE_TRANS_UP) currentSlideDurationMs = 1800UL;
  else if (cur.type == SLIDE_TRANS_CLOCK_IN || cur.type == SLIDE_TRANS_CLOCK_OUT) currentSlideDurationMs = 1500UL;
  else if (cur.type == SLIDE_TRANS_ALARM_IN || cur.type == SLIDE_TRANS_ALARM_OUT) currentSlideDurationMs = 1500UL;
  else if (cur.type == SLIDE_TRANS_TIMER_IN || cur.type == SLIDE_TRANS_TIMER_OUT) currentSlideDurationMs = 1500UL;
  else if (cur.type == SLIDE_TRANS_CAL_IN || cur.type == SLIDE_TRANS_CAL_OUT) currentSlideDurationMs = 2600UL;
  else if (cur.type == SLIDE_TRANS_LNC_IN || cur.type == SLIDE_TRANS_LNC_OUT) currentSlideDurationMs = 2800UL;
  else if (cur.type == SLIDE_TRANS_MTX_IN) { currentSlideDurationMs = 2100UL; if (cur.variant == 0) { mtxEye0 = random(0, 2); mtxEye1 = 1 - mtxEye0; } SlideItem nxt = carouselDeck.at((currentSlideIndex + 1) % carouselDeck.size()); mtxTargetType = nxt.type; mtxTargetNode = nxt.loraNodeIdx; }
  else if (cur.type == SLIDE_TRANS_MTX_OUT) { currentSlideDurationMs = 2200UL; mtxTargetType = lastSolidType; mtxTargetNode = lastSolidNode; }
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
  pinMode(36, OUTPUT); digitalWrite(36, LOW); delay(40); bool wire0Inited = false;
  if (cfg.intOledSda > 0 && cfg.intOledScl > 0 && cfg.intOledSda != 255) {
    if (cfg.intOledRst > 0 && cfg.intOledRst != 255) { pinMode(cfg.intOledRst, OUTPUT); digitalWrite(cfg.intOledRst, LOW); delay(20); digitalWrite(cfg.intOledRst, HIGH); delay(20); }
    intOled = new U8G2_SSD1306_128X64_NONAME_F_HW_I2C(U8G2_R0, cfg.intOledRst, cfg.intOledScl, cfg.intOledSda);
    intOled->setBusClock(400000); intOled->begin(); intOled->enableUTF8Print();
    if (cfg.internalOledEnabled) { intOled->setPowerSave(0); intOled->setContrast(getEffectiveBrightness(cfg.internalOledBrightness)); }
    else { intOled->clearBuffer(); intOled->sendBuffer(); intOled->setPowerSave(1); }
    wire0Inited = true;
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
    } else {
      extSpi.begin(cfg.extDispSclSclk, -1, cfg.extDispSdaMosi, cfg.extDispCs);
      Adafruit_ST7789* t89 = new Adafruit_ST7789(&extSpi, cfg.extDispCs, cfg.extDispDc, cfg.extDispRst); t89->init(cfg.extDispW, cfg.extDispH); t89->setRotation(1); extTft = t89;
    }
  } else if (cfg.extDispBus == 3) Serial2.begin(115200, SERIAL_8N1, cfg.extDispSclSclk, cfg.extDispSdaMosi);
  rebuildCarousel(); currentSlideDurationMs = (cfg.carouselSec == 0) ? 5000 : (unsigned long)cfg.carouselSec * 1000UL;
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
    if (state.batPct >= 0) {
      int fw = (state.batPct * 7) / 100; if (fw > 0) d->drawBox(x + 3, 35, fw, 4);
      if (state.batCharging && ((millis() / 400UL) % 2 == 0)) { d->setDrawColor(2); d->drawLine(x + 7, 34, x + 5, 37); d->drawLine(x + 5, 37, x + 8, 37); d->drawLine(x + 8, 37, x + 6, 39); d->setDrawColor(1); }
    }
    applyIconState(d, x, 32, 14, 10, (state.batPct >= 0) ? 0 : 1);
    bool wfOk = (cfg.radio24Mode == 1) || (WiFi.status() == WL_CONNECTED);
    if (cfg.radio24Mode == 1) { d->drawVLine(x + 7, 43, 8); d->drawLine(x + 7, 43, x + 10, 46); d->drawLine(x + 10, 46, x + 4, 49); d->drawLine(x + 4, 45, x + 10, 48); d->drawLine(x + 10, 48, x + 7, 50); }
    else { d->drawDisc(x + 7, 49, 1); d->drawHLine(x + 5, 47, 5); d->drawHLine(x + 3, 45, 9); d->drawHLine(x + 2, 43, 11); }
    applyIconState(d, x, 42, 14, 10, wfOk ? 0 : 1);
    d->drawVLine(x + 6, 54, 6); d->drawVLine(x + 7, 54, 6); d->drawDisc(x + 6, 60, 2); applyIconState(d, x, 53, 14, 10, !isnan(state.homeTemp) ? 0 : 1);
  } else {
    d->drawVLine(x + 7, 14, 6); d->drawLine(x + 4, 12, x + 10, 12); d->drawLine(x + 2, 14, x + 4, 17); d->drawLine(x + 12, 14, x + 10, 17); applyIconState(d, x, 11, 14, 10, (cfg.loraEnabled && state.loraDebug.indexOf("OK") >= 0) ? 0 : 1);
    d->drawFrame(x + 5, 24, 4, 4); d->drawBox(x + 2, 25, 2, 2); d->drawBox(x + 10, 25, 2, 2); applyIconState(d, x, 21, 14, 10, state.gpsHasFix ? 0 : 1);
    d->drawVLine(x + 3, 34, 6); d->drawVLine(x + 10, 34, 6); d->drawLine(x + 3, 34, x + 6, 37); d->drawLine(x + 10, 34, x + 7, 37); applyIconState(d, x, 32, 14, 10, state.mqttConnected ? 0 : 1);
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
    time_t gpsLoc = (getCurrentGpsEpoch() > 0) ? (getCurrentGpsEpoch() + cfg.gmtOffsetSec) : 0;
    time_t netLoc = (getCurrentNetEpoch() > 0) ? (getCurrentNetEpoch() + cfg.gmtOffsetSec) : 0;
    d->setFont(u8g2_font_6x12_tr); d->drawStr(0, 21, (formatTimeHMS(gpsLoc) + " GPS").c_str());
    d->setFont(u8g2_font_5x7_tf); char satBuf[SZ_16]; snprintf(satBuf, sizeof(satBuf), "S:%u", (unsigned)state.gpsSats);
    d->drawStr(76, 20, satBuf); d->drawHLine(0, 24, 104);
    unsigned long partMs = max(1000UL, currentSlideDurationMs / 2UL), elMs = millis() - lastSlideSwitchMs;
    int subIdx = (elMs / partMs) % 2; unsigned long subElMs = elMs % partMs; bool evenShow = (ntpSlideVisitCnt % 2 == 0); String midTxt = "";
    if (evenShow && subIdx == 0) { d->drawCircle(5, 34, 4); d->drawHLine(1, 34, 9); d->drawVLine(5, 30, 9); midTxt = (strlen(cfg.ntpPool) > 0) ? String(cfg.ntpPool) : String("NTP OFF"); }
    else if (evenShow && subIdx == 1) { d->drawFrame(3, 32, 4, 4); d->drawBox(0, 33, 2, 2); d->drawBox(8, 33, 2, 2); midTxt = state.gpsHasFix ? (String(state.curLat, 8) + " " + String(state.curLon, 8)) : "GPS: no fix"; }
    else if (!evenShow && subIdx == 0) { d->drawFrame(2, 30, 6, 9); d->drawBox(4, 29, 2, 1); d->drawBox(3, 33, 4, 5); midTxt = "USB:" + String(state.usbPresent ? "ON" : "OFF") + " BAT:" + (state.batPct >= 0 ? (String(state.batPct) + "% " + String(state.batVolts, 2) + "V") : "--"); if (state.solarPct >= 0) midTxt += " SOL:" + String(state.solarPct) + "%"; }
    else { d->drawRFrame(2, 29, 6, 10, 1); d->drawPixel(4, 37); midTxt = String(cfg.fixedLat, 8) + " " + String(cfg.fixedLon, 8); }
    d->setFont(u8g2_font_6x12_tr); int maxW = 88, tw = d->getStrWidth(midTxt.c_str()); d->setClipWindow(14, 25, 103, 42);
    if (tw <= maxW) d->drawStr(14 + (maxW - tw) / 2, 38, midTxt.c_str());
    else { int shift = (subElMs > 300) ? (((subElMs - 300) / 25) % (tw + 22)) : 0; d->drawStr(14 - shift, 38, midTxt.c_str()); d->drawStr(14 - shift + tw + 22, 38, midTxt.c_str()); }
    d->setMaxClipWindow(); d->drawHLine(0, 43, 104); d->setFont(u8g2_font_6x12_tr); d->drawStr(0, 58, (formatTimeHMS(netLoc) + " NET").c_str());
    d->setFont(u8g2_font_5x7_tf); char cntBuf[SZ_16]; snprintf(cntBuf, sizeof(cntBuf), "%lus", (unsigned long)state.ntpCountdownSec); d->drawStr(76, 57, cntBuf);
  } else if (tp == SLIDE_HOME || tp == SLIDE_NET || (tp == SLIDE_LORA && nodeIdx >= 0 && nodeIdx < (int)state.loraNodes.size())) {
    const char* zNames[4] = { "(дом)", "(улица)", "(внутри)", "(снаружи)" };
    String src = "";
    if (tp == SLIDE_HOME) src = String(zNames[cfg.weatherZone % 4]) + " Датчики";
    else if (tp == SLIDE_NET) src = "(улица) open-meteo.com";
    else {
      const LoraNodeData &n = state.loraNodes.at(nodeIdx);
      String nm = (n.aliasName.length() > 0) ? n.aliasName : n.shortName;
      src = String(zNames[cfg.weatherZone == 0 ? 1 : (cfg.weatherZone % 4)]) + " " + nm;
    }
    d->setFont(u8g2_font_6x12_t_cyrillic);
    d->drawUTF8(0, 11, "Погода: "); d->drawUTF8(101, 11, ".");
    int x0 = d->getUTF8Width("Погода: "), winW = 100 - x0, tw = d->getUTF8Width(src.c_str());
    d->setClipWindow(x0, 0, 100, 13);
    if (tw <= winW) d->drawUTF8(x0, 11, src.c_str());
    else { int sh = ((millis() - lastSlideSwitchMs) / 45UL) % (tw + 18); d->drawUTF8(x0 - sh, 11, src.c_str()); d->drawUTF8(x0 - sh + tw + 18, 11, src.c_str()); }
    d->setMaxClipWindow(); d->drawHLine(0, 14, 104);
    if (tp == SLIDE_HOME) {
      d->setFont(u8g2_font_10x20_tf); d->drawUTF8(0, 38, fmtTemp(state.homeTemp).c_str());
      d->drawTriangle(94, 22, 87, 28, 101, 28); d->drawFrame(89, 28, 11, 8); d->drawBox(93, 31, 3, 5);
      d->setFont(u8g2_font_6x12_t_cyrillic); d->drawUTF8(0, 58, ("H:" + (isnan(state.homeHum) ? "--" : String(state.homeHum, 0) + "%") + " " + fmtPress(state.homePress)).c_str());
    } else if (tp == SLIDE_NET) {
      d->setFont(u8g2_font_10x20_tf); d->drawUTF8(0, 38, fmtTemp(state.netTemp).c_str()); drawWeatherIconU8g2(d, 86, 20, state.netWeatherCode);
      d->setFont(u8g2_font_6x12_t_cyrillic); d->drawUTF8(0, 58, ("H:" + (isnan(state.netHum) ? "--" : String(state.netHum, 0) + "%") + " " + fmtPress(state.netPress)).c_str());
      drawWindWidgetU8g2(d, state.netWindSpeed, state.netWindDir);
    } else {
         const LoraNodeData &n = state.loraNodes.at(nodeIdx);
      d->setFont(u8g2_font_10x20_tf); d->drawUTF8(0, 38, fmtTemp(n.temp).c_str());
      d->setFont(u8g2_font_6x12_t_cyrillic); d->drawUTF8(0, 58, ("H:" + (isnan(n.hum) ? "--" : String(n.hum, 0) + "%") + " R:" + String(n.rssi)).c_str());
    }
  } else if (tp == SLIDE_CHAT) {
    d->setFont(u8g2_font_6x12_t_cyrillic); d->drawUTF8(0, 11, "ЧАТ (2xPRG=проч)"); d->drawHLine(0, 14, 104);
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
  for (uint8_t i = 0; i < 9; i++) {
    int col = i % 3, row = i / 3;
    int x = 1 + col * 42, y = 1 + row * 16;
    if (i == state.launcherIdx) {
      d->drawRBox(x, y, 40, 14, 2); d->setDrawColor(0);
    } else {
      d->drawRFrame(x, y, 40, 14, 2);
    }
    d->setFont(u8g2_font_5x7_tr);
    d->drawStr(x + (40 - d->getStrWidth(tags[i])) / 2, y + 10, tags[i]);
    d->setDrawColor(1);
  }
  d->drawHLine(0, 50, 128);
  d->setFont(u8g2_font_6x12_t_cyrillic);
  d->drawUTF8(2, 62, titles[state.launcherIdx].c_str());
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
  auto drawThickCap = [&](float cx, float topY, float wingX, float wingY, float thick) {
    int xM = (int)lroundf(cx), yM = (int)lroundf(topY);
    int xL = (int)lroundf(cx - wingX), xR = (int)lroundf(cx + wingX), yW = (int)lroundf(wingY);
    int dy = max(1, (int)lroundf(thick));
    d->drawTriangle(xL, yW, xM, yM, xM, yM + dy);
    d->drawTriangle(xL, yW, xM, yM + dy, xL, yW + dy);
    d->drawTriangle(xR, yW, xM, yM, xM, yM + dy);
    d->drawTriangle(xR, yW, xM, yM + dy, xR, yW + dy);
  };
  if (p < 0.25f) {
    float t = p / 0.25f, e = t * t * (3.0f - 2.0f * t);
    float lx = 38.0f + eyeCurX * (1.0f - e), rx = 90.0f + eyeCurX * (1.0f - e);
    float cy = 32.0f + eyeCurY * (1.0f - e), hh = (eyeCurH * 0.5f) * (1.0f - e) + 7.0f * e;
    float topY = cy - hh, wingY = topY + 14.0f * e, thick = (hh * 2.0f) * (1.0f - e) + 3.5f * e;
    drawThickCap(lx, topY, 15.0f, wingY, thick);
    drawThickCap(rx, topY, 15.0f, wingY, thick);
  } else if (p < 0.42f) {
    float t = (p - 0.25f) / 0.17f, e = t * t * (3.0f - 2.0f * t);
    drawThickCap(38.0f + 11.0f * e, 25.0f, 15.0f, 39.0f, 3.5f);
    drawThickCap(90.0f - 11.0f * e, 25.0f, 15.0f, 39.0f, 3.5f);
  } else if (p < 0.58f) {
    float t = (p - 0.42f) / 0.16f, e = t * t * (3.0f - 2.0f * t);
    float wX = 15.0f * (1.0f - e), wY = 39.0f + 14.0f * e;
    for (int k = 0; k < 3; k++) {
      d->drawLine(64, 39 + k, 49, 25 + k); d->drawLine(49, 25 + k, (int)lroundf(49.0f - wX), (int)lroundf(wY) + k);
      d->drawLine(64, 39 + k, 79, 25 + k); d->drawLine(79, 25 + k, (int)lroundf(79.0f + wX), (int)lroundf(wY) + k);
    }
  } else {
    static uint8_t lncCache[1024]; static unsigned long lastSnapAt = 0;
    if (millis() - lastSnapAt > 1200UL) { lastSnapAt = millis(); drawLauncherU8g2(d); memcpy(lncCache, d->getBufferPtr(), 1024); }
    float t = (p - 0.58f) / 0.42f, openP = (t > 0.35f) ? ((t - 0.35f) / 0.65f) : 0.0f;
    int holeR = (int)lroundf(openP * openP * 68.0f);
    memcpy(d->getBufferPtr(), lncCache, 1024); uint8_t* buf = d->getBufferPtr();
    for (int y = 0; y < 64; y++) {
      int idx = (y >> 3) * 128; bool outY = (abs(y - 32) > holeR);
      for (int x = 0; x < 128; x++) if (outY || abs(x - 64) > holeR) buf[idx + x] &= ~(1 << (y & 7));
    }
    for (int k = 0; k < 4; k++) {
      float ph = fmodf(t * 2.0f + k * 0.25f, 1.0f), rad = 14.0f + ph * ph * 46.0f;
      if (rad > holeR * 1.1f && rad <= 60.0f) {
        drawRotDiamond(d, 64.0f, 32.0f, rad, rad * 0.52f, 0.0f);
        int sq = (int)lroundf(rad * 0.65f);
        if (sq > holeR + 1 && sq < 30) d->drawFrame(64 - sq, 32 - sq, sq * 2, sq * 2);
      }
    }
    if (holeR > 2 && holeR < 64) d->drawFrame(64 - holeR, 32 - holeR, holeR * 2, holeR * 2);
  }
}
void renderSlideU8g2(U8G2* d, const SlideItem &s) {
  d->clearBuffer(); float rawP = constrain((float)(millis() - lastSlideSwitchMs) / (float)max(1UL, currentSlideDurationMs), 0.0f, 1.0f);
  float easeP = (rawP < 0.5f) ? (4.0f * rawP * rawP * rawP) : (1.0f - powf(-2.0f * rawP + 2.0f, 3.0f) / 2.0f);
  if (s.type == SLIDE_FACE) drawRoboEyesU8g2(d);
  else if (s.type == SLIDE_TRANS_DOWN || s.type == SLIDE_TRANS_UP) {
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
  else if (s.type == SLIDE_STATUS) {

    String aiTitle = (state.runtimeAiName.length() > 0) ? state.runtimeAiName : String(cfg.aiName); aiTitle.trim(); if (aiTitle.length() == 0) aiTitle = "AI";
    d->setFont(u8g2_font_6x12_t_cyrillic); int aiW = d->getUTF8Width(aiTitle.c_str()), aiX = max(44, 126 - aiW), mCenterX = 2 + (aiX - 4) / 2;
    d->drawRFrame(2, 1, 124, 43, 6); int tailX = constrain(aiX + aiW / 2, 14, 114); d->setDrawColor(0); d->drawHLine(tailX - 4, 43, 9); d->setDrawColor(1); d->drawLine(tailX - 4, 43, tailX, 48); d->drawLine(tailX + 4, 43, tailX, 48);
    int ox = (int)lroundf(eyeCurX * 0.25f), oy = (int)lroundf(eyeCurY * 0.2f), eh = max(2, (int)lroundf(eyeCurH * 0.32f));
    d->drawRBox(mCenterX - 9 + ox, 56 + oy - eh / 2, 7, eh, 1); d->drawRBox(mCenterX + 2 + ox, 56 + oy - eh / 2, 7, eh, 1); d->drawUTF8(aiX, 62, aiTitle.c_str());
    if (curDiagNodeType >= 0) { unsigned long el = millis() - lastSlideSwitchMs; drawDiagIcon(d, 10, 4, curDiagNodeType); d->drawUTF8(24, 13, curSysMsgLine1.c_str()); for (int k = 0; k < min(5, (int)(el / 1000UL) + 1); k++) d->drawDisc(32 + k * 15, 23, 2); if (el >= 5200UL) d->drawUTF8((128 - d->getUTF8Width(curSysMsgLine2.c_str())) / 2, 39, curSysMsgLine2.c_str()); }
    else if (curSysMsgLine2.length() > 0) { d->drawUTF8((128 - d->getUTF8Width(curSysMsgLine1.c_str())) / 2, 18, curSysMsgLine1.c_str()); d->drawUTF8((128 - d->getUTF8Width(curSysMsgLine2.c_str())) / 2, 36, curSysMsgLine2.c_str()); }
    else { d->setFont(u8g2_font_10x20_t_cyrillic); int wBig = d->getUTF8Width(curSysMsgLine1.c_str()); if (wBig <= 118) d->drawUTF8((128 - wBig) / 2, 29, curSysMsgLine1.c_str()); else { d->setFont(u8g2_font_6x12_t_cyrillic); d->drawUTF8(6, 28, curSysMsgLine1.c_str()); } }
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
  } else if (s.type == SLIDE_CALENDAR) drawCalendarSlideU8g2(d, ((millis() / 500UL) % 2 == 0));
  else if (s.type == SLIDE_TRANS_LNC_IN || s.type == SLIDE_TRANS_LNC_OUT) renderLauncherPortalU8g2(d, (s.type == SLIDE_TRANS_LNC_OUT), rawP);
  else if (s.type == SLIDE_LAUNCHER) drawLauncherU8g2(d);
  else drawStaticContentU8g2(d, s.type, s.loraNodeIdx);
}
void updateDisplays() {
  static unsigned long lastBrightChkMs = 0;
  if (state.brightnessDirty || (millis() - lastBrightChkMs >= 30000UL)) { state.brightnessDirty = false; lastBrightChkMs = millis(); applyDisplayBrightness(); }
  if (carouselDeck.empty()) rebuildCarousel();
  if (state.nextSlideRequested) {
    state.nextSlideRequested = false; nextCarouselSlide();
    while (!carouselDeck.empty() && isTransSlide(carouselDeck.at(currentSlideIndex % carouselDeck.size()).type)) nextCarouselSlide();
  }
  if (state.newChatAlert && cfg.chatScreenEnabled) { state.newChatAlert = false; rebuildCarousel(); for (size_t i = 0; i < carouselDeck.size(); i++) if (carouselDeck.at(i).type == SLIDE_CHAT) { currentSlideIndex = (int)i; lastSlideSwitchMs = millis(); currentSlideDurationMs = 10000UL; break; } }
  SlideItem curCheck = carouselDeck.at(currentSlideIndex % carouselDeck.size());
  bool autoAdvance = (!cfg.manualCarousel || isTransSlide(curCheck.type));
  if (autoAdvance && !state.menuOpen && !state.launcherActive && (millis() - lastSlideSwitchMs >= currentSlideDurationMs)) nextCarouselSlide();
  SlideItem activeSlide = state.launcherActive ? SlideItem{SLIDE_LAUNCHER, -1, 0} : carouselDeck.at(currentSlideIndex % carouselDeck.size());
  state.weatherSlideActive = (activeSlide.type == SLIDE_HOME || activeSlide.type == SLIDE_NET || activeSlide.type == SLIDE_LORA);
  state.chatSlideActive = (activeSlide.type == SLIDE_CHAT);
  bool anim = isAnimSlide(activeSlide.type); static unsigned long lastRenderMs = 0;
  if (millis() - lastRenderMs < (anim ? 33UL : 220UL)) return;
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
        rows[5] = en ? "Reboot" : "Перезагрузка";
        rows[6] = en ? "Language: ENG" : "Язык: РУС";
      }
 else if (lv == 1 && sb == 1) {
        hdr = "РАДИО 2.4 ГГЦ"; cnt = 4; rows[0] = "<- Назад";
        rows[1] = String(cfg.radio24Mode == 0 ? "* " : "  ") + "Wi-Fi";
        rows[2] = String(cfg.radio24Mode == 1 ? "* " : "  ") + "BLE";
        rows[3] = String(cfg.radio24Mode == 2 ? "* " : "  ") + "ВЫКЛ (Только LoRa)";
      } else if (lv == 1 && sb == 2) {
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
  bool hasOvl = state.menuOpen || (millis() < state.osdUntil);
  if (extU8g2 != nullptr || (intOled != nullptr && cfg.internalOledEnabled)) {
    if (i2cMutex == nullptr || xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(25)) == pdTRUE) {
      if (extU8g2 != nullptr) { if (!hasOvl) renderSlideU8g2(extU8g2, activeSlide); drawOverlayU8g2(extU8g2); }
      if (intOled != nullptr && cfg.internalOledEnabled) {
        bool oledAwake = (cfg.intOledSleepMode == 0) || (cfg.intOledSleepMode == 1 && (millis() < state.intOledWakeUntilMs || hasOvl));
        intOled->setPowerSave(oledAwake ? 0 : 1);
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
    else if (activeSlide.type == SLIDE_ALARM) { extTft->setTextColor(cAmb, cBg); extTft->setTextSize(2); extTft->setCursor(16, 12); extTft->print("ALARM"); char ab[8]; snprintf(ab, sizeof(ab), "%02u:%02u", cfg.alarmHour, cfg.alarmMin); extTft->setTextColor(cWht, cBg); extTft->setTextSize(4); extTft->setCursor(28, 46); extTft->print(ab); const char* wEn[7] = {"MO","TU","WE","TH","FR","SA","SU"}; extTft->setTextSize(1); for (int i = 0; i < 7; i++) { extTft->setCursor(12 + i * 30, extTft->height() - 20); if (cfg.alarmDaysMask & (1 << i)) { extTft->setTextColor((i >= 5) ? cRed : cCyan, cBg); extTft->print(wEn[i]); } else { extTft->setTextColor(cBg, cBg); extTft->print("  "); } } }
    else if (activeSlide.type == SLIDE_TIMER) { long remMs = (state.timerEndMs > millis()) ? (long)(state.timerEndMs - millis()) : 0L; uint32_t totSec = (uint32_t)(remMs / 1000L), hh = totSec / 3600UL, mm = (totSec % 3600UL) / 60UL, ss = totSec % 60UL, cs = (uint32_t)((remMs % 1000L) / 10L); extTft->setTextColor(cAmb, cBg); extTft->setTextSize(2); extTft->setCursor(16, 10); char hmBuf[16]; snprintf(hmBuf, sizeof(hmBuf), "TMR %02lu:%02lu", (unsigned long)hh, (unsigned long)mm); extTft->print(hmBuf); char ssssBuf[8]; snprintf(ssssBuf, sizeof(ssssBuf), "%02lu%02lu", (unsigned long)ss, (unsigned long)cs); extTft->setTextColor((totSec < 10) ? cRed : cWht, cBg); extTft->setTextSize(5); extTft->setCursor(24, 52); extTft->print(ssssBuf); }
    else { extTft->setTextColor(cCyan, cBg); extTft->setTextSize(2); extTft->setCursor(14, 16); extTft->print(formatTimeHMS(loc)); extTft->setTextColor(cWht, cBg); extTft->setCursor(14, 48); extTft->print("IN: " + fmtTemp(state.homeTemp)); extTft->setCursor(14, 76); extTft->print("OUT: " + fmtTemp(state.netTemp)); }
  }
}
#endif

