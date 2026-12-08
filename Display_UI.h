#ifndef DISPLAY_UI_H
#define DISPLAY_UI_H

#include "Config.h"
#include "Sensors_NTP.h"
#include "LoRa_Weather.h"
#include <Wire.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_ST7735.h>

// Встроенный OLED (на шине Wire(0))
U8G2_SSD1306_128X64_NONAME_F_HW_I2C* intOled = nullptr;

// Внешние дисплеи (инициализируются динамически согласно настройкам из веба)
U8G2* extU8g2 = nullptr;
Adafruit_GFX* extTft = nullptr;
SPIClass* extSpi = nullptr;
HardwareSerial bridgeSerial(2);

unsigned long lastDisplayDrawMs = 0;
unsigned long lastSlideSwitchMs = 0;
uint32_t currentSlideDurationMs = 5000;
int currentSlideIndex = 0;

// Типы слайдов карусели
enum SlideType {
  SLIDE_FACE = 0,       // Классическое лицо маскота + фраза + простые часы
  SLIDE_NTP = 1,        // NTP-часы (GPS время + NET время + рандомные глаза между ними)
  SLIDE_METEO_HOME = 2, // Погода ДОМ (BME280 + AHT10)
  SLIDE_METEO_NET = 3,  // Погода УЛИЦА (Open-Meteo)
  SLIDE_METEO_LORA = 4, // Погода удалённой мешки (параметр = индекс в state.loraNodes)
  SLIDE_CHAT = 5        // Чат / последние сообщения LoRa и ИИ
};

struct CarouselItem {
  SlideType type;
  int param; // Индекс узла LoRa для SLIDE_METEO_LORA
};

std::vector<CarouselItem> activeCarousel;

// ================= ПОСТРОЕНИЕ ДИНАМИЧЕСКОЙ КАРУСЕЛИ =================

void rebuildCarousel() {
  activeCarousel.clear();
  if (cfg.faceScreenEnabled) {
    activeCarousel.push_back({SLIDE_FACE, 0});
  }
  if (cfg.ntpScreenEnabled) {
    activeCarousel.push_back({SLIDE_NTP, 0});
  }
  // Метео ДОМ (если включен хотя бы один локальный датчик)
  if (cfg.bme280Enabled || cfg.aht10Enabled) {
    activeCarousel.push_back({SLIDE_METEO_HOME, 0});
  }
  // Метео УЛИЦА (из сети)
  activeCarousel.push_back({SLIDE_METEO_NET, 0});

  // Метео по каждому выбранному в вебе внешнему узлу LoRa
  for (size_t i = 0; i < state.loraNodes.size(); i++) {
    if (state.loraNodes[i].selectedForScreen) {
      activeCarousel.push_back({SLIDE_METEO_LORA, (int)i});
    }
  }

  // Экран ЧАТА
  if (cfg.chatScreenEnabled) {
    activeCarousel.push_back({SLIDE_CHAT, 0});
  }

  // Страховка: если всё выключено — оставляем Лицо
  if (activeCarousel.empty()) {
    activeCarousel.push_back({SLIDE_FACE, 0});
  }
  if (currentSlideIndex >= (int)activeCarousel.size()) {
    currentSlideIndex = 0;
  }
}

uint32_t getNextSlideDurationMs() {
  if (cfg.carouselSec == 0) {
    // 0 = рандом от 3 до 15 секунд
    return (uint32_t)random(3, 16) * 1000UL;
  }
  return (uint32_t)cfg.carouselSec * 1000UL;
}

void nextCarouselSlide() {
  rebuildCarousel();
  currentSlideIndex = (currentSlideIndex + 1) % activeCarousel.size();
  lastSlideSwitchMs = millis();
  currentSlideDurationMs = getNextSlideDurationMs();
}

// ================= ИНИЦИАЛИЗАЦИЯ ДИСПЛЕЕВ =================

void initDisplays() {
  // 1. Встроенный OLED внутри корпуса (Heltec V4: SDA=17, SCL=18, RST=21)
  if (cfg.internalOledEnabled) {
    if (cfg.intOledRst > 0) {
      pinMode(cfg.intOledRst, OUTPUT);
      digitalWrite(cfg.intOledRst, LOW);
      delay(20);
      digitalWrite(cfg.intOledRst, HIGH);
    }
    Wire.begin(cfg.intOledSda, cfg.intOledScl);
    intOled = new U8G2_SSD1306_128X64_NONAME_F_HW_I2C(U8G2_R0, cfg.intOledRst);
    intOled->begin();
    intOled->enableUTF8Print();
  }

  // 2. Внешний универсальный дисплей или UART-Bridge
  if (cfg.extDispBus == 0) return;

  if (cfg.extDispBus == 3) {
    // Режим UART-Bridge: отдаём JSON на внешний видео-контроллер (3.5"-7" / 50" ТВ)
    bridgeSerial.begin(115200, SERIAL_8N1, cfg.extDispSclSclk, cfg.extDispSdaMosi);
    return;
  }

  // Включение подсветки для цветных TFT (если назначена)
  if (cfg.extDispBl > 0 && cfg.extDispBl != 255) {
    pinMode(cfg.extDispBl, OUTPUT);
    digitalWrite(cfg.extDispBl, HIGH);
  }

  // Ч/Б OLED дисплеи (SSD1306 / SH1106) через U8g2
  if (cfg.extDispChip == 0 || cfg.extDispChip == 1) {
    uint8_t rst = (cfg.extDispRst == 0 || cfg.extDispRst == 255) ? U8X8_PIN_NONE : cfg.extDispRst;
    if (cfg.extDispBus == 1) {
      // I2C (программный I2C U8g2 позволяет назначить абсолютно любые пины!)
      if (cfg.extDispChip == 0) {
        extU8g2 = new U8G2_SSD1306_128X64_NONAME_F_SW_I2C(U8G2_R0, cfg.extDispSclSclk, cfg.extDispSdaMosi, rst);
      } else {
        extU8g2 = new U8G2_SH1106_128X64_NONAME_F_SW_I2C(U8G2_R0, cfg.extDispSclSclk, cfg.extDispSdaMosi, rst);
      }
    } else if (cfg.extDispBus == 2) {
      // SPI программный на любых пинах
      if (cfg.extDispChip == 0) {
        extU8g2 = new U8G2_SSD1306_128X64_NONAME_F_4W_SW_SPI(U8G2_R0, cfg.extDispSclSclk, cfg.extDispSdaMosi, cfg.extDispCs, cfg.extDispDc, rst);
      } else {
        extU8g2 = new U8G2_SH1106_128X64_NONAME_F_4W_SW_SPI(U8G2_R0, cfg.extDispSclSclk, cfg.extDispSdaMosi, cfg.extDispCs, cfg.extDispDc, rst);
      }
    }
    if (extU8g2) {
      extU8g2->begin();
      extU8g2->enableUTF8Print();
    }
  }
  // Цветные TFT дисплеи (ST7789 / ST7735) по SPI
  else if ((cfg.extDispChip == 2 || cfg.extDispChip == 3) && cfg.extDispBus == 2) {
    extSpi = new SPIClass(FSPI);
    extSpi->begin(cfg.extDispSclSclk, -1, cfg.extDispSdaMosi, cfg.extDispCs);
    int8_t rst = (cfg.extDispRst == 0 || cfg.extDispRst == 255) ? -1 : (int8_t)cfg.extDispRst;

    if (cfg.extDispChip == 2) {
      Adafruit_ST7789* tft89 = new Adafruit_ST7789(extSpi, cfg.extDispCs, cfg.extDispDc, rst);
      tft89->init(cfg.extDispW, cfg.extDispH);
      tft89->setRotation(1);
      tft89->fillScreen(ST77XX_BLACK);
      extTft = tft89;
    } else {
      Adafruit_ST7735* tft35 = new Adafruit_ST7735(extSpi, cfg.extDispCs, cfg.extDispDc, rst);
      tft35->initR(INITR_BLACKTAB);
      tft35->setRotation(1);
      tft35->fillScreen(ST77XX_BLACK);
      extTft = tft35;
    }
  }

  rebuildCarousel();
  currentSlideDurationMs = getNextSlideDurationMs();
}

// ================= ПОЛУЧЕНИЕ ГЛАЗ И ФРАЗЫ МАСКОТА =================

String getMascotBigEyes() {
  if (state.alarmRinging || state.timerRinging) return "! !";
  switch (cfg.mascotEmotion) {
    case 1: return "^   ^"; // Радость
    case 2: return "-   -"; // Спокойный
    case 3: return "O   O"; // Удивление
    case 4: return ">   <"; // Хитрый
    case 5: return "u   u"; // Сон
    default: {
      // Режим 0: Авто / Живой взгляд (периодическое моргание)
      unsigned long sec = millis() / 1000;
      if (sec % 7 == 0) return "-   -"; // Моргнул
      if (sec % 13 == 0) return "^   ^";
      return "o   o";
    }
  }
}

String getMascotCurrentPhrase() {
  if (state.facePhraseRuntime.length() > 0) return state.facePhraseRuntime;
  return String(cfg.mascotPhrase);
}

// ================= ОТРИСОВКА НА U8G2 (ВСТРОЕННЫЙ ИЛИ ВНЕШНИЙ OLED) =================

void renderSlideOnU8g2(U8G2* disp, CarouselItem item) {
  disp->clearBuffer();

  // Верхняя статусная строка мелким шрифтом (IP адрес и индикатор)
  disp->setFont(u8g2_font_5x7_tr);
  disp->setCursor(0, 7);
  disp->print("IP:" + state.ipAddress);

  if (item.type == SLIDE_FACE) {
    // 1. Классическое лицо маскота + простые часы + подпись снизу
    disp->setCursor(96, 7);
    disp->print(formatTimeHMS(getBestUtcEpoch(), false));

    disp->setFont(u8g2_font_logisoso22_tr);
    String eyes = getMascotBigEyes();
    int w = disp->getStrWidth(eyes.c_str());
    disp->setCursor((128 - w) / 2, 38);
    disp->print(eyes);

    disp->setFont(u8g2_font_6x12_t_cyrillic);
    String phr = getMascotCurrentPhrase();
    if (phr.length() > 21) phr = phr.substring(0, 21);
    disp->setCursor(0, 58);
    disp->print(phr);
  }
  else if (item.type == SLIDE_NTP) {
    // 2. NTP-часы: сверху мелкий IP, две строки времени с секундами и рандомные глаза между ними
    disp->setCursor(98, 7);
    disp->print("S:" + String(state.gpsSats));

    // Первая крупная строка: время GPS
    disp->setFont(u8g2_font_9x15B_tr);
    disp->setCursor(4, 24);
    disp->print(formatTimeHMS(getCurrentGpsUtc(), true) + " GPS");

    // Между ними: мини-глаза маскота (меняются каждую секунду)
    disp->setFont(u8g2_font_7x13B_tr);
    int ew = disp->getStrWidth(state.ntpEyeStr.c_str());
    disp->setCursor((128 - ew) / 2, 39);
    disp->print(state.ntpEyeStr);

    // Вторая крупная строка: время NET
    disp->setFont(u8g2_font_9x15B_tr);
    disp->setCursor(4, 57);
    disp->print(formatTimeHMS(getCurrentNetUtc(), true) + " NET");
  }
  else if (item.type == SLIDE_METEO_HOME) {
    disp->setFont(u8g2_font_6x12_t_cyrillic);
    disp->setCursor(0, 20);
    disp->print("МЕТЕО: ДОМ");
    disp->setFont(u8g2_font_9x15B_tr);
    disp->setCursor(0, 38);
    disp->print(fmtTemp(state.homeTemp) + "  " + (isnan(state.homeHum) ? "--" : String(state.homeHum, 0) + "%"));
    disp->setFont(u8g2_font_6x12_t_cyrillic);
    disp->setCursor(0, 56);
    disp->print("Давл: " + fmtPress(state.homePress));
  }
  else if (item.type == SLIDE_METEO_NET) {
    disp->setFont(u8g2_font_6x12_t_cyrillic);
    disp->setCursor(0, 20);
    disp->print("МЕТЕО: УЛИЦА (NET)");
    disp->setFont(u8g2_font_9x15B_tr);
    disp->setCursor(0, 38);
    disp->print(fmtTemp(state.netTemp) + "  " + (isnan(state.netHum) ? "--" : String(state.netHum, 0) + "%"));
    disp->setFont(u8g2_font_6x12_t_cyrillic);
    disp->setCursor(0, 56);
    disp->print("Давл: " + fmtPress(state.netPress));
  }
  else if (item.type == SLIDE_METEO_LORA) {
    disp->setFont(u8g2_font_6x12_t_cyrillic);
    if (item.param >= 0 && item.param < (int)state.loraNodes.size()) {
      LoraNodeData &nd = state.loraNodes[item.param];
      disp->setCursor(0, 20);
      disp->print("LORA: " + nd.shortName + " (" + String(nd.rssi) + "dB)");
      disp->setFont(u8g2_font_9x15B_tr);
      disp->setCursor(0, 38);
      disp->print(fmtTemp(nd.temp) + "  " + (isnan(nd.hum) ? "--" : String(nd.hum, 0) + "%"));
      disp->setFont(u8g2_font_6x12_t_cyrillic);
      disp->setCursor(0, 56);
      disp->print("Давл: " + fmtPress(nd.press));
    }
  }
  else if (item.type == SLIDE_CHAT) {
    disp->setFont(u8g2_font_6x12_t_cyrillic);
    disp->setCursor(0, 20);
    disp->print("ЧАТ / ЭФИР:");
    if (state.chatHistory.empty()) {
      disp->setCursor(0, 40);
      disp->print("Нет новых сообщений");
    } else {
      ChatMessage &last = state.chatHistory.back();
      disp->setCursor(0, 36);
      disp->print("[" + last.timeStr + "] " + last.sender + ":");
      String txt = last.text;
      if (txt.length() > 21) txt = txt.substring(0, 21);
      disp->setCursor(0, 54);
      disp->print(txt);
    }
  }

  disp->sendBuffer();
}

// Сводный системный экран для встроенного OLED (когда не включено дублирование)
void renderInternalSummaryOled() {
  if (!intOled) return;
  intOled->clearBuffer();
  intOled->setFont(u8g2_font_5x7_tr);

  intOled->setCursor(0, 8);
  intOled->print("IP: " + state.ipAddress);

  intOled->setCursor(0, 19);
  intOled->print("TIME: " + formatTimeHMS(getBestUtcEpoch(), true) + (getCurrentGpsUtc() > 1700000000 ? " [GPS]" : " [NET]"));

  intOled->setCursor(0, 30);
  intOled->print("SAT:" + String(state.gpsSats) + " ACC:+-" + fmtDist(state.accuracyMeters));

  intOled->setCursor(0, 41);
  intOled->print("IN: " + fmtTemp(state.homeTemp) + " " + (isnan(state.homeHum) ? "--" : String(state.homeHum, 0) + "%"));

  intOled->setCursor(0, 52);
  intOled->print("OUT:" + fmtTemp(state.netTemp) + " LORA RX:" + String(state.loraRxCount));

  intOled->setCursor(0, 63);
  intOled->print("NODE:" + String(cfg.nodeShortName) + " " + String(cfg.loraFreq, 3) + "MHz");

  intOled->sendBuffer();
}

// ================= ОТРИСОВКА НА ЦВЕТНОМ TFT (ST7789 / ST7735) =================

void renderSlideOnTft(CarouselItem item) {
  if (!extTft) return;
  int W = extTft->width();
  int H = extTft->height();
  bool isLarge = (W >= 240);

  extTft->fillScreen(ST77XX_BLACK);

  // Верхняя строка мелким шрифтом: IP-адрес на всех экранах
  extTft->setTextSize(1);
  extTft->setTextColor(ST77XX_CYAN);
  extTft->setCursor(6, 6);
  extTft->print("IP: " + state.ipAddress);

  if (item.type == SLIDE_FACE) {
    extTft->setCursor(W - 45, 6);
    extTft->setTextColor(ST77XX_YELLOW);
    extTft->print(formatTimeHMS(getBestUtcEpoch(), false));

    // Большие глаза маскота по центру
    extTft->setTextSize(isLarge ? 4 : 2);
    extTft->setTextColor(ST77XX_GREEN);
    String eyes = getMascotBigEyes();
    int cx = (W - eyes.length() * (isLarge ? 24 : 12)) / 2;
    extTft->setCursor(max(4, cx), H / 2 - 20);
    extTft->print(eyes);

    // Подпись/фраза внизу
    extTft->setTextSize(isLarge ? 2 : 1);
    extTft->setTextColor(ST77XX_WHITE);
    extTft->setCursor(8, H - (isLarge ? 36 : 20));
    extTft->print(getMascotCurrentPhrase());
  }
  else if (item.type == SLIDE_NTP) {
    extTft->setCursor(W - 60, 6);
    extTft->setTextColor(ST77XX_GREEN);
    extTft->print("SAT:" + String(state.gpsSats));

    // Строка 1: Время со спутников GPS
    extTft->setTextSize(isLarge ? 3 : 2);
    extTft->setTextColor(ST77XX_GREEN);
    extTft->setCursor(10, H / 4);
    extTft->print(formatTimeHMS(getCurrentGpsUtc(), true) + " GPS");

    // Между ними: мини-глаза маскота (меняются каждую секунду)
    extTft->setTextSize(isLarge ? 2 : 1);
    extTft->setTextColor(ST77XX_CYAN);
    int ex = (W - state.ntpEyeStr.length() * (isLarge ? 12 : 6)) / 2;
    extTft->setCursor(max(10, ex), H / 2 - 6);
    extTft->print(state.ntpEyeStr);

    // Строка 2: Время из Интернета NET
    extTft->setTextSize(isLarge ? 3 : 2);
    extTft->setTextColor(ST77XX_YELLOW);
    extTft->setCursor(10, (H * 3) / 4 - 10);
    extTft->print(formatTimeHMS(getCurrentNetUtc(), true) + " NET");
  }
  else if (item.type == SLIDE_METEO_HOME || item.type == SLIDE_METEO_NET || item.type == SLIDE_METEO_LORA) {
    String title = "HOME";
    float t = state.homeTemp, h = state.homeHum, p = state.homePress;
    uint16_t color = ST77XX_ORANGE;

    if (item.type == SLIDE_METEO_NET) {
      title = "OUTDOOR (NET)";
      t = state.netTemp; h = state.netHum; p = state.netPress;
      color = ST77XX_CYAN;
    } else if (item.type == SLIDE_METEO_LORA && item.param < (int)state.loraNodes.size()) {
      LoraNodeData &nd = state.loraNodes[item.param];
      title = "LORA: " + nd.shortName;
      t = nd.temp; h = nd.hum; p = nd.press;
      color = ST77XX_GREEN;
    }

    extTft->setTextSize(isLarge ? 2 : 1);
    extTft->setTextColor(color);
    extTft->setCursor(10, 28);
    extTft->print(title);

    extTft->setTextSize(isLarge ? 4 : 2);
    extTft->setTextColor(ST77XX_WHITE);
    extTft->setCursor(10, H / 2 - 15);
    extTft->print(fmtTemp(t));

    extTft->setTextSize(isLarge ? 2 : 1);
    extTft->setTextColor(ST77XX_YELLOW);
    extTft->setCursor(10, H - 45);
    extTft->print("H: " + (isnan(h) ? "--" : String(h, 0) + "%") + "  P: " + fmtPress(p));
  }
  else if (item.type == SLIDE_CHAT) {
    extTft->setTextSize(isLarge ? 2 : 1);
    extTft->setTextColor(ST77XX_MAGENTA);
    extTft->setCursor(10, 26);
    extTft->print("CHAT / LORA");

    extTft->setTextColor(ST77XX_WHITE);
    if (state.chatHistory.empty()) {
      extTft->setCursor(10, H / 2);
      extTft->print("No messages");
    } else {
      ChatMessage &last = state.chatHistory.back();
      extTft->setCursor(10, 54);
      extTft->setTextColor(ST77XX_YELLOW);
      extTft->print("[" + last.timeStr + "] " + last.sender);
      extTft->setCursor(10, 82);
      extTft->setTextColor(ST77XX_WHITE);
      extTft->print(last.text);
    }
  }
}

// ================= ОТПРАВКА JSON В UART-BRIDGE (3.5"-7" / 50" ТВ) =================

void sendBridgeJsonFrame() {
  if (cfg.extDispBus != 3) return;
  String json = "{";
  json += "\"ip\":\"" + state.ipAddress + "\",";
  json += "\"t_gps\":\"" + formatTimeHMS(getCurrentGpsUtc(), true) + "\",";
  json += "\"t_net\":\"" + formatTimeHMS(getCurrentNetUtc(), true) + "\",";
  json += "\"ntp_eye\":\"" + state.ntpEyeStr + "\",";
  json += "\"big_eye\":\"" + getMascotBigEyes() + "\",";
  json += "\"phrase\":\"" + getMascotCurrentPhrase() + "\",";
  json += "\"in_t\":\"" + fmtTemp(state.homeTemp) + "\",";
  json += "\"out_t\":\"" + fmtTemp(state.netTemp) + "\"";
  json += "}";
  bridgeSerial.println(json);
}

// ================= ОБНОВЛЕНИЕ ВСЕХ ЭКРАНОВ В LOOP =================

void updateDisplays() {
  unsigned long nowMs = millis();

  // Если пришло новое сообщение в чат — принудительно переключаем карусель на слайд ЧАТА
  if (state.newChatAlert && cfg.chatScreenEnabled) {
    state.newChatAlert = false;
    rebuildCarousel();
    for (size_t i = 0; i < activeCarousel.size(); i++) {
      if (activeCarousel[i].type == SLIDE_CHAT) {
        currentSlideIndex = (int)i;
        lastSlideSwitchMs = nowMs;
        currentSlideDurationMs = 10000; // Показываем новое сообщение 10 сек
        break;
      }
    }
  }

  // Переключение слайдов карусели по таймеру (или рандому 3..15 сек)
  if (nowMs - lastSlideSwitchMs >= currentSlideDurationMs) {
    nextCarouselSlide();
  }

  // Перерисовка экранов 1 раз в секунду (чтобы тикали секунды и менялись глаза)
  if (nowMs - lastDisplayDrawMs >= 1000) {
    lastDisplayDrawMs = nowMs;
    if (activeCarousel.empty()) rebuildCarousel();
    CarouselItem curItem = activeCarousel[currentSlideIndex];

    // 1. Внешний дисплей / Видео-мост
    if (cfg.extDispBus == 3) {
      sendBridgeJsonFrame();
    } else if (extU8g2) {
      renderSlideOnU8g2(extU8g2, curItem);
    } else if (extTft) {
      renderSlideOnTft(curItem);
    }

    // 2. Встроенный OLED внутри корпуса (сводка или дубликат внешнего экрана)
    if (cfg.internalOledEnabled && intOled) {
      if (cfg.internalOledMirror) {
        renderSlideOnU8g2(intOled, curItem);
      } else {
        renderInternalSummaryOled();
      }
    }
  }
}

#endif
