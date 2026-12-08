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
#include "Sensors_NTP.h"

enum SlideType {
  SLIDE_FACE = 0,
  SLIDE_CLOCK,
  SLIDE_NTP,
  SLIDE_HOME,
  SLIDE_NET,
  SLIDE_LORA,
  SLIDE_CHAT
};

struct SlideItem {
  SlideType type;
  int loraNodeIdx;
};

static std::vector<SlideItem> carouselDeck;
static int currentSlideIndex = 0;
static unsigned long lastSlideSwitchMs = 0;
static unsigned long currentSlideDurationMs = 5000;

U8G2* intOled = nullptr;
U8G2* extU8g2 = nullptr;
Adafruit_GFX* extTft = nullptr;
SPIClass extSpi(FSPI);

void applyDisplayBrightness() {
  if (intOled != nullptr && cfg.internalOledEnabled) {
    intOled->setContrast(cfg.internalOledBrightness);
  }
  if (extU8g2 != nullptr) {
    extU8g2->setContrast(cfg.extDispBrightness);
  }
  if (extTft != nullptr && cfg.extDispBl > 0 && cfg.extDispBl != 255) {
    analogWrite(cfg.extDispBl, cfg.extDispBrightness);
  }
}

void rebuildCarousel() {
  carouselDeck.clear();
  if (cfg.faceScreenEnabled)  carouselDeck.push_back({SLIDE_FACE, -1});
  if (cfg.clockScreenEnabled) carouselDeck.push_back({SLIDE_CLOCK, -1});
  if (cfg.ntpScreenEnabled)   carouselDeck.push_back({SLIDE_NTP, -1});
  if (cfg.sensorBaroModel > 0 || cfg.sensorHumModel > 0) {
    carouselDeck.push_back({SLIDE_HOME, -1});
  }
  carouselDeck.push_back({SLIDE_NET, -1});

  for (size_t i = 0; i < state.loraNodes.size(); i++) {
    if (state.loraNodes.at(i).selectedForScreen) {
      carouselDeck.push_back({SLIDE_LORA, (int)i});
    }
  }
  if (cfg.chatScreenEnabled) carouselDeck.push_back({SLIDE_CHAT, -1});
  if (carouselDeck.empty()) carouselDeck.push_back({SLIDE_FACE, -1});
  if (currentSlideIndex >= (int)carouselDeck.size()) currentSlideIndex = 0;
}

void nextCarouselSlide() {
  rebuildCarousel();
  if (!carouselDeck.empty()) {
    currentSlideIndex = (currentSlideIndex + 1) % carouselDeck.size();
  }
  lastSlideSwitchMs = millis();
  currentSlideDurationMs = (cfg.carouselSec == 0) ? random(3000, 15001) : ((unsigned long)cfg.carouselSec * 1000UL);
}
void initDisplays() {
  // Включаем питание Vext (GPIO 36 = LOW) для встроенного OLED на Heltec V4
  pinMode(36, OUTPUT);
  digitalWrite(36, LOW);
  delay(40);

  if (cfg.internalOledEnabled) {
    if (cfg.intOledRst > 0 && cfg.intOledRst != 255) {
      pinMode(cfg.intOledRst, OUTPUT);
      digitalWrite(cfg.intOledRst, LOW);
      delay(20);
      digitalWrite(cfg.intOledRst, HIGH);
      delay(20);
    }
    intOled = new U8G2_SSD1306_128X64_NONAME_F_SW_I2C(U8G2_R0, cfg.intOledScl, cfg.intOledSda, cfg.intOledRst);
    intOled->begin();
    intOled->enableUTF8Print();
    intOled->setContrast(cfg.internalOledBrightness);
  }

  if (cfg.extDispBus == 1) {
    if (cfg.extDispChip == 1) {
      extU8g2 = new U8G2_SH1106_128X64_NONAME_F_SW_I2C(U8G2_R0, cfg.extDispSclSclk, cfg.extDispSdaMosi, cfg.extDispRst);
    } else {
      extU8g2 = new U8G2_SSD1306_128X64_NONAME_F_SW_I2C(U8G2_R0, cfg.extDispSclSclk, cfg.extDispSdaMosi, cfg.extDispRst);
    }
    extU8g2->begin();
    extU8g2->enableUTF8Print();
    extU8g2->setContrast(cfg.extDispBrightness);
  } else if (cfg.extDispBus == 2) {
    if (cfg.extDispBl > 0 && cfg.extDispBl != 255) {
      pinMode(cfg.extDispBl, OUTPUT);
      analogWrite(cfg.extDispBl, cfg.extDispBrightness);
    }
    if (cfg.extDispChip == 0 || cfg.extDispChip == 1) {
      extU8g2 = new U8G2_SSD1306_128X64_NONAME_F_4W_SW_SPI(U8G2_R0, cfg.extDispSclSclk, cfg.extDispSdaMosi, cfg.extDispCs, cfg.extDispDc, cfg.extDispRst);
      extU8g2->begin();
      extU8g2->enableUTF8Print();
      extU8g2->setContrast(cfg.extDispBrightness);
    } else if (cfg.extDispChip == 3) {
      extSpi.begin(cfg.extDispSclSclk, -1, cfg.extDispSdaMosi, cfg.extDispCs);
      Adafruit_ST7735* tft35 = new Adafruit_ST7735(&extSpi, cfg.extDispCs, cfg.extDispDc, cfg.extDispRst);
      tft35->initR(INITR_BLACKTAB);
      tft35->setRotation(1);
      extTft = tft35;
    } else {
      extSpi.begin(cfg.extDispSclSclk, -1, cfg.extDispSdaMosi, cfg.extDispCs);
      Adafruit_ST7789* tft89 = new Adafruit_ST7789(&extSpi, cfg.extDispCs, cfg.extDispDc, cfg.extDispRst);
      tft89->init(cfg.extDispW, cfg.extDispH);
      tft89->setRotation(1);
      extTft = tft89;
    }
  } else if (cfg.extDispBus == 3) {
    Serial2.begin(115200, SERIAL_8N1, cfg.extDispSclSclk, cfg.extDispSdaMosi);
  }

  rebuildCarousel();
  currentSlideDurationMs = (cfg.carouselSec == 0) ? 5000 : (unsigned long)cfg.carouselSec * 1000UL;
}
void drawWeatherIconU8g2(U8G2* d, int x, int y, int wCode) {
  if (wCode < 0) return;
  if (wCode == 0) {
    d->drawCircle(x + 10, y + 10, 5);
    d->drawLine(x + 10, y + 1, x + 10, y + 3);
    d->drawLine(x + 10, y + 17, x + 10, y + 19);
    d->drawLine(x + 1, y + 10, x + 3, y + 10);
    d->drawLine(x + 17, y + 10, x + 19, y + 10);
    d->drawLine(x + 4, y + 4, x + 6, y + 6);
    d->drawLine(x + 14, y + 14, x + 16, y + 16);
    d->drawLine(x + 14, y + 6, x + 16, y + 4);
    d->drawLine(x + 4, y + 16, x + 6, y + 14);
  } else if (wCode >= 1 && wCode <= 3) {
    d->drawDisc(x + 8, y + 10, 4);
    d->drawDisc(x + 14, y + 9, 5);
    d->drawBox(x + 6, y + 10, 12, 5);
  } else if (wCode >= 45 && wCode <= 48) {
    d->drawHLine(x + 3, y + 6, 15);
    d->drawHLine(x + 5, y + 10, 13);
    d->drawHLine(x + 2, y + 14, 16);
  } else if ((wCode >= 51 && wCode <= 67) || (wCode >= 80 && wCode <= 82)) {
    d->drawDisc(x + 8, y + 7, 3);
    d->drawDisc(x + 13, y + 6, 4);
    d->drawBox(x + 6, y + 7, 11, 4);
    d->drawLine(x + 7, y + 13, x + 5, y + 18);
    d->drawLine(x + 12, y + 13, x + 10, y + 18);
    d->drawLine(x + 16, y + 13, x + 14, y + 18);
  } else if ((wCode >= 71 && wCode <= 77) || (wCode >= 85 && wCode <= 86)) {
    d->drawLine(x + 10, y + 3, x + 10, y + 17);
    d->drawLine(x + 3, y + 10, x + 17, y + 10);
    d->drawLine(x + 5, y + 5, x + 15, y + 15);
    d->drawLine(x + 15, y + 5, x + 5, y + 15);
  } else if (wCode >= 95) {
    d->drawDisc(x + 8, y + 7, 3);
    d->drawDisc(x + 13, y + 6, 4);
    d->drawBox(x + 6, y + 7, 11, 4);
    d->drawLine(x + 12, y + 11, x + 9, y + 15);
    d->drawLine(x + 9, y + 15, x + 13, y + 15);
    d->drawLine(x + 13, y + 15, x + 10, y + 20);
  }
}

void drawHomeIconU8g2(U8G2* d, int x, int y) {
  d->drawTriangle(x + 10, y + 2, x + 2, y + 10, x + 18, y + 10);
  d->drawFrame(x + 4, y + 10, 13, 9);
  d->drawBox(x + 9, y + 13, 3, 6);
}
void drawWeatherIconTft(Adafruit_GFX* t, int x, int y, int wCode, int s) {
  if (wCode < 0) return;
  uint16_t sunCol = 0xFFE0, cloudCol = 0xCE79, rainCol = 0x3DDF, snowCol = 0xFFFF;
  if (wCode == 0) {
    t->fillCircle(x + 14 * s, y + 14 * s, 7 * s, sunCol);
    t->drawLine(x + 14 * s, y + 2 * s, x + 14 * s, y + 26 * s, sunCol);
    t->drawLine(x + 2 * s, y + 14 * s, x + 26 * s, y + 14 * s, sunCol);
  } else if (wCode >= 1 && wCode <= 3) {
    t->fillCircle(x + 10 * s, y + 14 * s, 6 * s, cloudCol);
    t->fillCircle(x + 18 * s, y + 12 * s, 7 * s, cloudCol);
    t->fillRect(x + 8 * s, y + 14 * s, 15 * s, 6 * s, cloudCol);
  } else if (wCode >= 45 && wCode <= 48) {
    t->fillRect(x + 4 * s, y + 8 * s, 20 * s, 2 * s, cloudCol);
    t->fillRect(x + 6 * s, y + 14 * s, 18 * s, 2 * s, cloudCol);
    t->fillRect(x + 3 * s, y + 20 * s, 22 * s, 2 * s, cloudCol);
  } else if ((wCode >= 51 && wCode <= 67) || (wCode >= 80 && wCode <= 82)) {
    t->fillCircle(x + 10 * s, y + 10 * s, 5 * s, cloudCol);
    t->fillCircle(x + 17 * s, y + 9 * s, 6 * s, cloudCol);
    t->fillRect(x + 8 * s, y + 10 * s, 14 * s, 5 * s, cloudCol);
    t->drawLine(x + 9 * s, y + 17 * s, x + 6 * s, y + 25 * s, rainCol);
    t->drawLine(x + 15 * s, y + 17 * s, x + 12 * s, y + 25 * s, rainCol);
    t->drawLine(x + 21 * s, y + 17 * s, x + 18 * s, y + 25 * s, rainCol);
  } else if ((wCode >= 71 && wCode <= 77) || (wCode >= 85 && wCode <= 86)) {
    t->drawLine(x + 14 * s, y + 4 * s, x + 14 * s, y + 24 * s, snowCol);
    t->drawLine(x + 4 * s, y + 14 * s, x + 24 * s, y + 14 * s, snowCol);
    t->drawLine(x + 7 * s, y + 7 * s, x + 21 * s, y + 21 * s, snowCol);
    t->drawLine(x + 21 * s, y + 7 * s, x + 7 * s, y + 21 * s, snowCol);
  } else if (wCode >= 95) {
    t->fillCircle(x + 10 * s, y + 10 * s, 5 * s, cloudCol);
    t->fillCircle(x + 17 * s, y + 9 * s, 6 * s, cloudCol);
    t->drawLine(x + 15 * s, y + 15 * s, x + 11 * s, y + 21 * s, sunCol);
    t->drawLine(x + 11 * s, y + 21 * s, x + 16 * s, y + 21 * s, sunCol);
    t->drawLine(x + 16 * s, y + 21 * s, x + 12 * s, y + 27 * s, sunCol);
  }
}
void drawMascotFaceU8g2(U8G2* d) {
  if (state.voiceListening) {
    d->drawFrame(34, 10, 22, 22);
    d->drawBox(41, 17, 8, 8);
    d->drawHLine(59, 30, 10);
    d->drawFrame(74, 16, 14, 14);
    d->drawBox(79, 21, 4, 4);
    return;
  }

  // Живое моргание раз в 4 секунды на 180 мс
  bool isBlink = ((millis() % 4200) < 180);
  if (isBlink) {
    d->drawBox(36, 20, 18, 3);
    d->drawBox(74, 20, 18, 3);
    return;
  }

  int mode = cfg.mascotEmotion;
  if (mode == 0) {
    time_t loc = getActiveLocalTime();
    int hr = 12;
    if (loc > 0) { struct tm ti; gmtime_r(&loc, &ti); hr = ti.tm_hour; }
    if (hr >= 10 && hr < 19) mode = 1;
    else if ((hr >= 6 && hr < 10) || (hr >= 19 && hr < 23)) mode = 2;
    else mode = 3;
  }
  if (mode == 1) {
    d->drawBox(36, 12, 18, 18);
    d->drawBox(74, 12, 18, 18);
  } else if (mode == 2) {
    d->drawFrame(36, 12, 18, 18); d->drawBox(36, 21, 18, 9);
    d->drawFrame(74, 12, 18, 18); d->drawBox(74, 21, 18, 9);
  } else if (mode == 3) {
    d->drawFrame(36, 12, 18, 18);
    d->drawFrame(74, 12, 18, 18);
  } else if (mode == 4) {
    d->drawBox(36, 12, 18, 18);
    d->drawFrame(74, 16, 16, 12);
  } else {
    d->drawBox(36, 24, 18, 4);
    d->drawBox(74, 24, 18, 4);
  }
}

void renderSlideU8g2(U8G2* d, const SlideItem &s) {
  d->clearBuffer();

  if (s.type == SLIDE_FACE) {
    drawMascotFaceU8g2(d);
    String phr = (state.facePhraseRuntime.length() > 0) ? state.facePhraseRuntime : String(cfg.mascotPhrase);
    d->setFont(u8g2_font_6x12_t_cyrillic);
    int w = d->getUTF8Width(phr.c_str());
    int x = (w < 128) ? ((128 - w) / 2) : 0;
    d->drawUTF8(x, 54, phr.c_str());
  }
  else if (s.type == SLIDE_CLOCK) {
    time_t loc = getActiveLocalTime();
    String tStr = formatTimeHM(loc);
    String dStr = formatDateDMY(loc);
    d->setFont(u8g2_font_logisoso28_tr);
    int w = d->getStrWidth(tStr.c_str());
    d->drawStr((128 - w) / 2, 38, tStr.c_str());

    d->setFont(u8g2_font_6x12_tr);
    int dw = d->getStrWidth(dStr.c_str());
    d->drawStr((128 - dw) / 2, 58, dStr.c_str());
  }
  else if (s.type == SLIDE_NTP) {
    d->setFont(u8g2_font_5x7_tr);
    d->drawStr(0, 7, ("IP:" + state.ipAddress).c_str());

    time_t gpsLoc = (getCurrentGpsEpoch() > 0) ? (getCurrentGpsEpoch() + cfg.gmtOffsetSec) : 0;
    time_t netLoc = (getCurrentNetEpoch() > 0) ? (getCurrentNetEpoch() + cfg.gmtOffsetSec) : 0;

    d->setFont(u8g2_font_7x14B_tr);
    d->drawStr(4, 23, (formatTimeHMS(gpsLoc) + " GPS").c_str());

    d->setFont(u8g2_font_6x12_tr);
    int ew = d->getStrWidth(state.ntpEyeStr.c_str());
    d->drawStr((128 - ew) / 2, 39, state.ntpEyeStr.c_str());

    d->setFont(u8g2_font_7x14B_tr);
    d->drawStr(4, 57, (formatTimeHMS(netLoc) + " NET").c_str());
  }
  else if (s.type == SLIDE_HOME) {
    d->setFont(u8g2_font_6x12_t_cyrillic);
    d->drawUTF8(0, 11, "ДОМ (Датчики)");
    d->drawHLine(0, 14, 128);

    d->setFont(u8g2_font_10x20_tf);
    d->drawUTF8(2, 38, fmtTemp(state.homeTemp).c_str());
    drawHomeIconU8g2(d, 102, 20);

    d->setFont(u8g2_font_6x12_t_cyrillic);
    String sub = "Влажн: " + (isnan(state.homeHum) ? "--" : String(state.homeHum, 0) + "%") +
                 "  " + fmtPress(state.homePress);
    d->drawUTF8(0, 58, sub.c_str());
  }
  else if (s.type == SLIDE_NET) {
    d->setFont(u8g2_font_6x12_t_cyrillic);
    d->drawUTF8(0, 11, "УЛИЦА (Интернет)");
    d->drawHLine(0, 14, 128);

    d->setFont(u8g2_font_10x20_tf);
    d->drawUTF8(2, 38, fmtTemp(state.netTemp).c_str());
    drawWeatherIconU8g2(d, 102, 20, state.netWeatherCode);

    d->setFont(u8g2_font_6x12_t_cyrillic);
    String sub = "Влажн: " + (isnan(state.netHum) ? "--" : String(state.netHum, 0) + "%") +
                 "  " + fmtPress(state.netPress);
    d->drawUTF8(0, 58, sub.c_str());
  }
  else if (s.type == SLIDE_LORA && s.loraNodeIdx >= 0 && s.loraNodeIdx < (int)state.loraNodes.size()) {
    const LoraNodeData &n = state.loraNodes.at(s.loraNodeIdx);
    d->setFont(u8g2_font_6x12_t_cyrillic);
    String hdr = "УЗЕЛ: " + n.shortName + " [" + n.via + "]";
    d->drawUTF8(0, 11, hdr.c_str());
    d->drawHLine(0, 14, 128);

    d->setFont(u8g2_font_10x20_tf);
    d->drawUTF8(2, 38, fmtTemp(n.temp).c_str());

    d->setFont(u8g2_font_6x12_t_cyrillic);
    String sub = "H:" + (isnan(n.hum) ? "--" : String(n.hum, 0) + "%") + " RSSI:" + String(n.rssi);
    d->drawUTF8(0, 58, sub.c_str());
  }
  else if (s.type == SLIDE_CHAT) {
    d->setFont(u8g2_font_6x12_t_cyrillic);
    d->drawUTF8(0, 11, "ЧАТ / СООБЩЕНИЯ");
    d->drawHLine(0, 14, 128);
    if (state.chatHistory.empty()) {
      d->drawUTF8(0, 38, "Нет новых сообщений");
    } else {
      const ChatMessage &m = state.chatHistory.back();
      String line1 = m.timeStr + " [" + m.sender + "]:";
      d->drawUTF8(0, 28, line1.c_str());
      d->drawUTF8(0, 44, m.text.substring(0, 21).c_str());
      if (m.text.length() > 21) d->drawUTF8(0, 58, m.text.substring(21, 42).c_str());
    }
  }
  d->sendBuffer();
}
void renderInternalSummaryU8g2(U8G2* d) {
  d->clearBuffer();
  d->setFont(u8g2_font_5x7_tr);
  d->drawStr(0, 7, ("IP: " + state.ipAddress).c_str());

  time_t loc = getActiveLocalTime();
  d->setFont(u8g2_font_7x14B_tr);
  d->drawStr(0, 22, formatTimeHMS(loc).c_str());

  d->setFont(u8g2_font_5x7_tr);
  String gpsLine = "SAT:" + String(state.gpsSats) + " +/-" + fmtDist(state.accuracyMeters);
  d->drawStr(0, 33, gpsLine.c_str());

  String tempLine = "IN:" + fmtTemp(state.homeTemp) + " OUT:" + fmtTemp(state.netTemp);
  d->drawStr(0, 45, tempLine.c_str());

  String meshLine = "L:" + String(state.loraRxCount) + "/" + String(state.loraTxCount) +
                    " N:" + String(state.loraNodes.size()) + (state.mqttConnected ? " MQ" : "");
  d->drawStr(0, 58, meshLine.c_str());
  d->sendBuffer();
}

void renderSlideTft(Adafruit_GFX* t, const SlideItem &s) {
  t->fillScreen(0x0000);
  int w = t->width();
  int h = t->height();
  int scale = (w >= 240) ? 2 : 1;

  if (s.type == SLIDE_FACE) {
    uint16_t eyeCol = state.voiceListening ? 0xF81F : 0x07FF;
    int cx = w / 2, cy = h / 2 - 15;
    if (state.voiceListening) {
      t->fillRect(cx - 48 * scale, cy - 18 * scale, 28 * scale, 28 * scale, eyeCol);
      t->fillRect(cx - 8 * scale, cy + 6 * scale, 16 * scale, 4 * scale, eyeCol);
      t->drawRect(cx + 22 * scale, cy - 12 * scale, 18 * scale, 18 * scale, eyeCol);
    } else {
      t->fillRect(cx - 45 * scale, cy - 15 * scale, 24 * scale, 24 * scale, eyeCol);
      t->fillRect(cx + 21 * scale, cy - 15 * scale, 24 * scale, 24 * scale, eyeCol);
    }
    t->setTextColor(0xFFFF);
    t->setTextSize(scale);
    t->setCursor(10, h - 30 * scale);
    String phr = (state.facePhraseRuntime.length() > 0) ? state.facePhraseRuntime : String(cfg.mascotPhrase);
    t->print(phr);
  }
  else if (s.type == SLIDE_CLOCK) {
    time_t loc = getActiveLocalTime();
    t->setTextColor(0x07E0);
    t->setTextSize(scale + 2);
    t->setCursor(12, h / 2 - 20);
    t->print(formatTimeHMS(loc));

    t->setTextColor(0xCE79);
    t->setTextSize(scale);
    t->setCursor(w / 4, h / 2 + 25);
    t->print(formatDateDMY(loc));
  }
  else if (s.type == SLIDE_NTP) {
    t->setTextColor(0x8410);
    t->setTextSize(scale);
    t->setCursor(8, 8);
    t->print("IP: " + state.ipAddress);

    time_t gpsLoc = (getCurrentGpsEpoch() > 0) ? (getCurrentGpsEpoch() + cfg.gmtOffsetSec) : 0;
    time_t netLoc = (getCurrentNetEpoch() > 0) ? (getCurrentNetEpoch() + cfg.gmtOffsetSec) : 0;

    t->setTextColor(0x07E0);
    t->setTextSize(scale + 1);
    t->setCursor(10, h / 4);
    t->print(formatTimeHMS(gpsLoc) + " GPS");

    t->setTextColor(0x07FF);
    t->setCursor(w / 2 - 20 * scale, h / 2);
    t->print(state.ntpEyeStr);

    t->setTextColor(0xFFE0);
    t->setCursor(10, (h * 3) / 4);
    t->print(formatTimeHMS(netLoc) + " NET");
  }
  else if (s.type == SLIDE_HOME || s.type == SLIDE_NET || s.type == SLIDE_LORA) {
    t->setTextColor(0x07FF);
    t->setTextSize(scale);
    t->setCursor(10, 12);
    float tempVal = NAN, humVal = NAN, pressVal = NAN;

    if (s.type == SLIDE_HOME) {
      t->print("HOME SENSORS");
      tempVal = state.homeTemp; humVal = state.homeHum; pressVal = state.homePress;
    } else if (s.type == SLIDE_NET) {
      t->print("OUTDOOR (NET)");
      tempVal = state.netTemp; humVal = state.netHum; pressVal = state.netPress;
      drawWeatherIconTft(t, w - 36 * scale, h / 2 - 18 * scale, state.netWeatherCode, scale);
    } else if (s.loraNodeIdx >= 0 && s.loraNodeIdx < (int)state.loraNodes.size()) {
      const LoraNodeData &n = state.loraNodes.at(s.loraNodeIdx);
      t->print("NODE: " + n.shortName + " [" + n.via + "]");
      tempVal = n.temp; humVal = n.hum; pressVal = n.press;
    }

    t->setTextColor(0xFFFF);
    t->setTextSize(scale + 2);
    t->setCursor(10, h / 2 - 15);
    t->print(fmtTemp(tempVal));

    t->setTextColor(0xCE79);
    t->setTextSize(scale);
    t->setCursor(10, h - 32 * scale);
    t->print("H: " + (isnan(humVal) ? "--" : String(humVal, 0) + "%") + "  " + fmtPress(pressVal));
  }
  else if (s.type == SLIDE_CHAT) {
    t->setTextColor(0xF81F);
    t->setTextSize(scale);
    t->setCursor(10, 12);
    t->print("MESSAGES / AI");
    t->setTextColor(0xFFFF);
    t->setCursor(10, 40 * scale);
    if (state.chatHistory.empty()) {
      t->print("No messages");
    } else {
      const ChatMessage &m = state.chatHistory.back();
      t->println(m.timeStr + " [" + m.sender + "]");
      t->setCursor(10, 62 * scale);
      t->print(m.text);
    }
  }
}

void updateDisplays() {
  if (state.brightnessDirty) {
    state.brightnessDirty = false;
    applyDisplayBrightness();
  }
  if (state.nextSlideRequested) {
    state.nextSlideRequested = false;
    nextCarouselSlide();
  }
  if (state.newChatAlert && cfg.chatScreenEnabled) {
    state.newChatAlert = false;
    rebuildCarousel();
    for (size_t i = 0; i < carouselDeck.size(); i++) {
      if (carouselDeck.at(i).type == SLIDE_CHAT) {
        currentSlideIndex = (int)i;
        lastSlideSwitchMs = millis();
        currentSlideDurationMs = 10000UL;
        break;
      }
    }
  }
  if (millis() - lastSlideSwitchMs >= currentSlideDurationMs) nextCarouselSlide();

  static unsigned long lastRenderMs = 0;
  if (millis() - lastRenderMs < 250) return;
  lastRenderMs = millis();

  if (carouselDeck.empty()) rebuildCarousel();
  SlideItem activeSlide = carouselDeck.at(currentSlideIndex % carouselDeck.size());

  if (extU8g2 != nullptr) renderSlideU8g2(extU8g2, activeSlide);
  if (extTft != nullptr)  renderSlideTft(extTft, activeSlide);

  if (intOled != nullptr && cfg.internalOledEnabled) {
    if (cfg.internalOledMirror || (extU8g2 == nullptr && extTft == nullptr && cfg.extDispBus == 0)) {
      renderSlideU8g2(intOled, activeSlide);
    } else {
      renderInternalSummaryU8g2(intOled);
    }
  }

  static unsigned long lastUartJsonMs = 0;
  if (cfg.extDispBus == 3 && (millis() - lastUartJsonMs >= 1000)) {
    lastUartJsonMs = millis();
    time_t gpsLoc = (getCurrentGpsEpoch() > 0) ? (getCurrentGpsEpoch() + cfg.gmtOffsetSec) : 0;
    time_t netLoc = (getCurrentNetEpoch() > 0) ? (getCurrentNetEpoch() + cfg.gmtOffsetSec) : 0;
    String j = "{\"t_gps\":\"" + formatTimeHMS(gpsLoc) + "\"," +
               "\"t_net\":\"" + formatTimeHMS(netLoc) + "\"," +
               "\"eye\":\"" + state.ntpEyeStr + "\"," +
               "\"w_code\":" + String(state.netWeatherCode) + "," +
               "\"in_t\":" + (isnan(state.homeTemp) ? "null" : String(convTemp(state.homeTemp), 1)) + "," +
               "\"out_t\":" + (isnan(state.netTemp) ? "null" : String(convTemp(state.netTemp), 1)) + "}";
    Serial2.println(j);
  }
}

#endif
