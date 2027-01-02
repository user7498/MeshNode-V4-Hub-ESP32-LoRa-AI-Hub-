#ifndef SENSORS_H
#define SENSORS_H
#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <TinyGPSPlus.h>
#include "Config.h"
#define IDX_0 0
#define IDX_2 2
#define sensorWire Wire
TinyGPSPlus gps;
HardwareSerial gpsSerial(1);
static int32_t bmeDigT1 = 0, bmeDigT2 = 0, bmeDigT3 = 0;
static int32_t bmeDigP1 = 0, bmeDigP2 = 0, bmeDigP3 = 0, bmeDigP4 = 0, bmeDigP5 = 0;
static int32_t bmeDigP6 = 0, bmeDigP7 = 0, bmeDigP8 = 0, bmeDigP9 = 0;
static int32_t bmeDigH1 = 0, bmeDigH2 = 0, bmeDigH3 = 0, bmeDigH4 = 0, bmeDigH5 = 0, bmeDigH6 = 0;
static uint8_t bmeAddr = 0x76;
static bool bmeReady = false;
static bool ahtReady = false;
static bool shtReady = false;
static bool bhReady = false;
static volatile uint8_t irqClickCount = 0;
static volatile bool irqLongPressed = false;
static volatile unsigned long irqDownMs = 0;
static volatile unsigned long irqLastUpMs = 0;
static volatile uint32_t windPulseCount = 0;
static unsigned long lastWindCalcMs = 0;
void triggerNodeScan();
void triggerJarvisWake();
extern time_t getActiveLocalTime();
extern void applySerialCleanBoot();
extern void switchCleanBootRadio();

uint8_t getBoardDiagLedPin() {
#if CONFIG_IDF_TARGET_ESP32S3
  return 35;
#elif CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32C6 || CONFIG_IDF_TARGET_ESP32H2
  return 8;
#elif CONFIG_IDF_TARGET_ESP32S2
  return 15;
#else
  return 2;
#endif
}

void IRAM_ATTR onWindPulseIsr() { windPulseCount++; }

void IRAM_ATTR onButtonIsr() {
  bool pressed = (digitalRead(cfg.btnPin) == LOW);
  unsigned long now = millis();
  if (pressed) {
    if (irqDownMs == 0) irqDownMs = now;
  } else {
    if (irqDownMs > 0 && (now - irqDownMs > 35) && (now - irqDownMs < 1750)) {
      irqClickCount++; irqLastUpMs = now;
    }
    irqDownMs = 0;
  }
}
uint8_t i2cRead8(uint8_t addr, uint8_t reg) {
  sensorWire.beginTransmission(addr);
  sensorWire.write(reg);
  if (sensorWire.endTransmission(false) != 0) return 0;
  sensorWire.requestFrom(addr, (uint8_t)1);
  return sensorWire.available() ? sensorWire.read() : 0;
}
uint16_t i2cRead16LE(uint8_t addr, uint8_t reg) {
  sensorWire.beginTransmission(addr);
  sensorWire.write(reg);
  if (sensorWire.endTransmission(false) != 0) return 0;
  sensorWire.requestFrom(addr, (uint8_t)2);
  uint16_t l = sensorWire.available() ? sensorWire.read() : 0;
  uint16_t h = sensorWire.available() ? sensorWire.read() : 0;
  return (h << 8) | l;
}
bool initBmeBmp280() {
  if (cfg.sensorBaroModel == 0) return false;
  uint8_t addrs[IDX_2] = { 0x76, 0x77 };
  for (int i = 0; i < 2; i++) {
    uint8_t chip = i2cRead8(addrs[i], 0xD0);
    if (chip == 0x60 || chip == 0x58) {
      bmeAddr = addrs[i];
      bmeDigT1 = i2cRead16LE(bmeAddr, 0x88);
      bmeDigT2 = (int16_t)i2cRead16LE(bmeAddr, 0x8A);
      bmeDigT3 = (int16_t)i2cRead16LE(bmeAddr, 0x8C);
      bmeDigP1 = i2cRead16LE(bmeAddr, 0x8E);
      bmeDigP2 = (int16_t)i2cRead16LE(bmeAddr, 0x90);
      bmeDigP3 = (int16_t)i2cRead16LE(bmeAddr, 0x92);
      bmeDigP4 = (int16_t)i2cRead16LE(bmeAddr, 0x94);
      bmeDigP5 = (int16_t)i2cRead16LE(bmeAddr, 0x96);
      bmeDigP6 = (int16_t)i2cRead16LE(bmeAddr, 0x98);
      bmeDigP7 = (int16_t)i2cRead16LE(bmeAddr, 0x9A);
      bmeDigP8 = (int16_t)i2cRead16LE(bmeAddr, 0x9C);
      bmeDigP9 = (int16_t)i2cRead16LE(bmeAddr, 0x9E);
      if (chip == 0x60) {
        bmeDigH1 = i2cRead8(bmeAddr, 0xA1);
        bmeDigH2 = (int16_t)i2cRead16LE(bmeAddr, 0xE1);
        bmeDigH3 = i2cRead8(bmeAddr, 0xE3);
        int8_t e4 = (int8_t)i2cRead8(bmeAddr, 0xE4);
        int8_t e5 = (int8_t)i2cRead8(bmeAddr, 0xE5);
        int8_t e6 = (int8_t)i2cRead8(bmeAddr, 0xE6);
        bmeDigH4 = (e4 << 4) | (e5 & 0x0F);
        bmeDigH5 = (e6 << 4) | (e5 >> 4);
        bmeDigH6 = (int8_t)i2cRead8(bmeAddr, 0xE7);
        sensorWire.beginTransmission(bmeAddr); sensorWire.write(0xF2); sensorWire.write(0x01); sensorWire.endTransmission();
      }
      sensorWire.beginTransmission(bmeAddr); sensorWire.write(0xF4); sensorWire.write(0x27); sensorWire.endTransmission();
      return true;
    }
  }
  return false;
}
bool initAhtSensor() {
  if (cfg.sensorHumModel != 1 && cfg.sensorHumModel != 2) return false;
  sensorWire.beginTransmission(0x38);
  if (sensorWire.endTransmission() != 0) return false;
  sensorWire.beginTransmission(0x38);
  sensorWire.write(cfg.sensorHumModel == 2 ? 0xBE : 0xE1);
  sensorWire.write(0x08); sensorWire.write(0x00);
  sensorWire.endTransmission();
  delay(20);
  return true;
}
bool initSht31Sensor() {
  if (cfg.sensorHumModel != 3) return false;
  sensorWire.beginTransmission(0x44);
  return (sensorWire.endTransmission() == 0);
}
bool initBh1750Sensor() {
  if (cfg.sensorLightModel != 1) return false;
  sensorWire.beginTransmission(0x23);
  if (sensorWire.endTransmission() != 0) return false;
  sensorWire.beginTransmission(0x23);
  sensorWire.write(0x10);
  sensorWire.endTransmission();
  return true;
}

static bool magReady = false;
float calcMagDeclination(double lat, double lon) {
  float rLat = lat * 0.0174533f, rLon = lon * 0.0174533f;
  float dec = 11.5f * sinf(rLon - 0.52f) * cosf(rLat * 0.8f) - 4.2f * sinf(2.0f * rLon - 1.1f);
  return constrain(dec, -30.0f, 35.0f);
}

bool initCompassSensor() {
  if (cfg.compassModel == 1) {
    sensorWire.beginTransmission(0x0D);
    if (sensorWire.endTransmission() == 0) {
      sensorWire.beginTransmission(0x0D); sensorWire.write(0x0B); sensorWire.write(0x01); sensorWire.endTransmission();
      sensorWire.beginTransmission(0x0D); sensorWire.write(0x09); sensorWire.write(0x1D); sensorWire.endTransmission();
      return true;
    }
  } else if (cfg.compassModel == 2) {
    sensorWire.beginTransmission(0x1E);
    if (sensorWire.endTransmission() == 0) {
      sensorWire.beginTransmission(0x1E); sensorWire.write(0x02); sensorWire.write(0x00); sensorWire.endTransmission();
      return true;
    }
  } else if (cfg.compassModel == 3) {
    sensorWire.beginTransmission(0x10);
    if (sensorWire.endTransmission() == 0) {
      sensorWire.beginTransmission(0x10); sensorWire.write(0x4B); sensorWire.write(0x01); sensorWire.endTransmission();
      sensorWire.beginTransmission(0x10); sensorWire.write(0x4C); sensorWire.write(0x00); sensorWire.endTransmission();
      return true;
    }
  }
  return false;
}

void updateHybridCompass() {
  if (magReady) {
    int16_t mx = 0, my = 0; bool ok = false;
    if (cfg.compassModel == 1) {
      sensorWire.beginTransmission(0x0D); sensorWire.write(0x00); sensorWire.endTransmission(false);
      if (sensorWire.requestFrom((uint8_t)0x0D, (uint8_t)6) >= 6) {
        mx = (int16_t)(sensorWire.read() | (sensorWire.read() << 8));
        my = (int16_t)(sensorWire.read() | (sensorWire.read() << 8));
        sensorWire.read(); sensorWire.read(); ok = true;
      }
    } else if (cfg.compassModel == 2) {
      sensorWire.beginTransmission(0x1E); sensorWire.write(0x03); sensorWire.endTransmission(false);
      if (sensorWire.requestFrom((uint8_t)0x1E, (uint8_t)6) >= 6) {
        mx = (int16_t)((sensorWire.read() << 8) | sensorWire.read());
        sensorWire.read(); sensorWire.read();
        my = (int16_t)((sensorWire.read() << 8) | sensorWire.read()); ok = true;
      }
    } else if (cfg.compassModel == 3) {
      sensorWire.beginTransmission(0x10); sensorWire.write(0x42); sensorWire.endTransmission(false);
      if (sensorWire.requestFrom((uint8_t)0x10, (uint8_t)4) >= 4) {
        mx = ((int16_t)(sensorWire.read() | (sensorWire.read() << 8))) >> 3;
        my = ((int16_t)(sensorWire.read() | (sensorWire.read() << 8))) >> 3; ok = true;
      }
    }
    if (ok && (mx != 0 || my != 0)) {
      float hd = atan2f((float)my, (float)mx) * 57.29578f + cfg.magDeclination + cfg.magMountOffset;
      while (hd < 0.0f) hd += 360.0f; while (hd >= 360.0f) hd -= 360.0f;
      state.curHeadingDeg = hd; state.headingValid = true; return;
    }
  }
  if (state.gpsHasFix && gps.speed.isValid() && gps.course.isValid() && gps.speed.kmph() >= 2.5) {
    state.curHeadingDeg = (float)gps.course.deg();
    state.headingValid = true;
  }
}

float readDs18b20Temp(uint8_t pin) {
  if (pin == 0 || pin == 255) return NAN;
  pinMode(pin, OUTPUT); digitalWrite(pin, LOW); delayMicroseconds(480);
  pinMode(pin, INPUT_PULLUP); delayMicroseconds(70);
  bool pres = (digitalRead(pin) == LOW);
  delayMicroseconds(410);
  if (!pres) return NAN;
  auto owWrite = [&](uint8_t b) {
    for (int i = 0; i < 8; i++) {
      pinMode(pin, OUTPUT); digitalWrite(pin, LOW);
      delayMicroseconds((b & 1) ? 6 : 60);
      pinMode(pin, INPUT_PULLUP);
      delayMicroseconds((b & 1) ? 64 : 10);
      b >>= 1;
    }
  };
  auto owRead = [&]() -> uint8_t {
    uint8_t r = 0;
    for (int i = 0; i < 8; i++) {
      pinMode(pin, OUTPUT); digitalWrite(pin, LOW); delayMicroseconds(6);
      pinMode(pin, INPUT_PULLUP); delayMicroseconds(9);
      if (digitalRead(pin)) r |= (1 << i);
      delayMicroseconds(55);
    }
    return r;
  };
  owWrite(0xCC); owWrite(0x44);
  delay(100);
  pinMode(pin, OUTPUT); digitalWrite(pin, LOW); delayMicroseconds(480);
  pinMode(pin, INPUT_PULLUP); delayMicroseconds(480);
  owWrite(0xCC); owWrite(0xBE);
  uint8_t l = owRead(), h = owRead();
  int16_t raw = (int16_t)((h << 8) | l);
  float t = raw / 16.0f;
  return (t > -55.0f && t < 125.0f) ? t : NAN;
}
TwoWire extSensWire(1);
static bool extWire1Inited = false;

void readExtI2cSensors() {
  bool anyActive = false;
  for (int i = 0; i < 4; i++) if (cfg.extSens[i].model > 0) anyActive = true;
  if (!anyActive) return;
  uint8_t sda = (cfg.extI2cSda > 0 && cfg.extI2cSda != 255) ? cfg.extI2cSda : cfg.sensorSdaPin;
  uint8_t scl = (cfg.extI2cScl > 0 && cfg.extI2cScl != 255) ? cfg.extI2cScl : cfg.sensorSclPin;
  if (sda == 0 || sda == 255 || scl == 0 || scl == 255) return;
  TwoWire *w = &sensorWire;
  if (sda != cfg.sensorSdaPin || scl != cfg.sensorSclPin) {
    if (!extWire1Inited) { extSensWire.begin(sda, scl, 50000UL); extWire1Inited = true; }
    w = &extSensWire;
  }
  for (int i = 0; i < 4; i++) {
    uint8_t m = cfg.extSens[i].model;
    if (m == 0) { state.extTemp[i] = NAN; state.extHum[i] = NAN; state.extPress[i] = NAN; continue; }
    float t = NAN, h = NAN, p = NAN;
    if (m == 1 || m == 2) { // SHT31 (0x44 / 0x45)
      uint8_t ad = (m == 2) ? 0x45 : 0x44;
      w->beginTransmission(ad); w->write(0x2C); w->write(0x06);
      if (w->endTransmission() == 0) {
        delay(18);
        if (w->requestFrom(ad, (uint8_t)6) >= 6) {
          uint16_t rt = (w->read() << 8) | w->read(); w->read();
          uint16_t rh = (w->read() << 8) | w->read(); w->read();
          t = -45.0f + 175.0f * (rt / 65535.0f); h = 100.0f * (rh / 65535.0f);
        }
      }
    } else if (m == 3) { // SHT40 / SHT45 (0x44)
      w->beginTransmission(0x44); w->write(0xFD);
      if (w->endTransmission() == 0) {
        delay(12);
        if (w->requestFrom((uint8_t)0x44, (uint8_t)6) >= 6) {
          uint16_t rt = (w->read() << 8) | w->read(); w->read();
          uint16_t rh = (w->read() << 8) | w->read(); w->read();
          t = -45.0f + 175.0f * (rt / 65535.0f);
          h = constrain(-6.0f + 125.0f * (rh / 65535.0f), 0.0f, 100.0f);
        }
      }
    } else if (m == 4 || m == 5) { // BME280 / BMP280 (0x76 / 0x77)
      uint8_t ad = (m == 5) ? 0x77 : 0x76;
      w->beginTransmission(ad); w->write(0xD0);
      if (w->endTransmission(false) == 0 && w->requestFrom(ad, (uint8_t)1) >= 1) {
        uint8_t id = w->read();
        if (id == 0x60 || id == 0x58) {
          auto r16 = [&](uint8_t r) -> uint16_t { w->beginTransmission(ad); w->write(r); w->endTransmission(false); w->requestFrom(ad, (uint8_t)2); uint8_t l = w->read(); return (w->read() << 8) | l; };
          uint16_t t1 = r16(0x88); int16_t t2 = (int16_t)r16(0x8A), t3 = (int16_t)r16(0x8C);
          uint16_t p1 = r16(0x8E); int16_t p2 = (int16_t)r16(0x90), p3 = (int16_t)r16(0x92), p4 = (int16_t)r16(0x94), p5 = (int16_t)r16(0x96), p6 = (int16_t)r16(0x98), p7 = (int16_t)r16(0x9A), p8 = (int16_t)r16(0x9C), p9 = (int16_t)r16(0x9E);
          w->beginTransmission(ad); w->write(0xF4); w->write(0x27); w->endTransmission(); delay(12);
          w->beginTransmission(ad); w->write(0xF7); w->endTransmission(false);
          if (w->requestFrom(ad, (uint8_t)6) >= 6) {
            int32_t ap = ((uint32_t)w->read() << 12) | ((uint32_t)w->read() << 4) | (w->read() >> 4);
            int32_t at = ((uint32_t)w->read() << 12) | ((uint32_t)w->read() << 4) | (w->read() >> 4);
            int32_t v1 = ((((at >> 3) - (t1 << 1))) * t2) >> 11;
            int32_t v2 = (((((at >> 4) - t1) * ((at >> 4) - t1)) >> 12) * t3) >> 14;
            int32_t tf = v1 + v2; t = ((tf * 5 + 128) >> 8) / 100.0f;
            int64_t x1 = (int64_t)tf - 128000, x2 = x1 * x1 * p6 + ((x1 * p5) << 17) + ((int64_t)p4 << 35);
            x1 = ((x1 * x1 * p3) >> 8) + ((x1 * p2) << 12); x1 = (((((int64_t)1) << 47) + x1)) * p1 >> 33;
            if (x1 != 0) { int64_t pr = 1048576 - ap; pr = (((pr << 31) - x2) * 3125) / x1; x1 = ((int64_t)p9 * (pr >> 13) * (pr >> 13)) >> 25; x2 = ((int64_t)p8 * pr) >> 19; p = ((((pr + x1 + x2) >> 8) + ((int64_t)p7 << 4)) / 256.0f) * 0.00750062f; }
          }
        }
      }
    }
    state.extTemp[i] = t; state.extHum[i] = h; state.extPress[i] = p;
    if (!isnan(t) || !isnan(h) || !isnan(p)) state.extLastMs[i] = millis();
  }
}

void readLocalWeatherSensors() {
  readExtI2cSensors();
  state.ledTempFlashUntil = millis() + 80UL;
  float tBaro = NAN, hBaro = NAN, pMm = NAN, tAht = NAN, hAht = NAN;
  if (bmeReady) {
    sensorWire.beginTransmission(bmeAddr); sensorWire.write(0xF7); sensorWire.endTransmission(false);
    sensorWire.requestFrom(bmeAddr, (uint8_t)8);
    if (sensorWire.available() >= 8) {
      int32_t adcP = ((uint32_t)sensorWire.read() << 12) | ((uint32_t)sensorWire.read() << 4) | (sensorWire.read() >> 4);
      int32_t adcT = ((uint32_t)sensorWire.read() << 12) | ((uint32_t)sensorWire.read() << 4) | (sensorWire.read() >> 4);
      int32_t adcH = ((uint32_t)sensorWire.read() << 8) | sensorWire.read();
      int32_t v1 = ((((adcT >> 3) - (bmeDigT1 << 1))) * bmeDigT2) >> 11;
      int32_t v2 = (((((adcT >> 4) - bmeDigT1) * ((adcT >> 4) - bmeDigT1)) >> 12) * bmeDigT3) >> 14;
      int32_t tFine = v1 + v2;
      tBaro = ((tFine * 5 + 128) >> 8) / 100.0f;
      int64_t p1 = (int64_t)tFine - 128000;
      int64_t p2 = p1 * p1 * (int64_t)bmeDigP6 + ((p1 * (int64_t)bmeDigP5) << 17) + ((int64_t)bmeDigP4 << 35);
      p1 = ((p1 * p1 * (int64_t)bmeDigP3) >> 8) + ((p1 * (int64_t)bmeDigP2) << 12);
      p1 = (((((int64_t)1) << 47) + p1)) * (int64_t)bmeDigP1 >> 33;
      if (p1 != 0) {
        int64_t p = 1048576 - adcP;
        p = (((p << 31) - p2) * 3125) / p1;
        p1 = ((int64_t)bmeDigP9 * (p >> 13) * (p >> 13)) >> 25;
        p2 = ((int64_t)bmeDigP8 * p) >> 19;
        pMm = ((((p + p1 + p2) >> 8) + ((int64_t)bmeDigP7 << 4)) / 256.0f) * 0.00750062f;
      }
      if (cfg.sensorBaroModel == 1 && bmeDigH1 > 0) {
        int32_t vh = tFine - 76800;
        vh = (((((adcH << 14) - (bmeDigH4 << 20) - (bmeDigH5 * vh)) + 16384) >> 15) *
              (((((((vh * bmeDigH6) >> 10) * (((vh * bmeDigH3) >> 11) + 32768)) >> 10) + 2097152) * bmeDigH2 + 8192) >> 14));
        vh = vh - (((((vh >> 15) * (vh >> 15)) >> 7) * bmeDigH1) >> 4);
        vh = (vh < 0 ? 0 : (vh > 419430400 ? 419430400 : vh));
        hBaro = (vh >> 12) / 1024.0f;
      }
    }
  }
  if (ahtReady) {
    sensorWire.beginTransmission(0x38);
    sensorWire.write(0xAC); sensorWire.write(0x33); sensorWire.write(0x00);
    sensorWire.endTransmission();
    delay(75);
    sensorWire.requestFrom(0x38, (uint8_t)6);
    if (sensorWire.available() >= 6) {
      uint8_t st = sensorWire.read();
      uint32_t rawH = ((uint32_t)sensorWire.read() << 12) | ((uint32_t)sensorWire.read() << 4) | (sensorWire.read() >> 4);
      uint32_t rawT = ((uint32_t)(sensorWire.read() & 0x0F) << 16) | ((uint32_t)sensorWire.read() << 8) | sensorWire.read();
      if ((st & 0x80) == 0) { hAht = (rawH * 100.0f) / 1048576.0f; tAht = ((rawT * 200.0f) / 1048576.0f) - 50.0f; }
    }
  } else if (shtReady) {
    sensorWire.beginTransmission(0x44);
    sensorWire.write(0x2C); sensorWire.write(0x06);
    sensorWire.endTransmission();
    delay(20);
    sensorWire.requestFrom(0x44, (uint8_t)6);
    if (sensorWire.available() >= 6) {
      uint16_t st = (sensorWire.read() << 8) | sensorWire.read(); sensorWire.read();
      uint16_t sh = (sensorWire.read() << 8) | sensorWire.read(); sensorWire.read();
      tAht = -45.0f + 175.0f * ((float)st / 65535.0f);
      hAht = 100.0f * ((float)sh / 65535.0f);
    }
  }
  float tDs = (cfg.sensorDs18Pin > 0 && cfg.sensorDs18Pin != 255) ? readDs18b20Temp(cfg.sensorDs18Pin) : NAN;
  float rawT = !isnan(tDs) ? tDs : (!isnan(tAht) ? tAht : tBaro);
  state.homeTemp = isnan(rawT) ? NAN : (rawT + cfg.tempOffset);
  state.homeHum = !isnan(hAht) ? hAht : hBaro;
  state.homePress = pMm;
  if (!isnan(pMm) && pMm > 500.0f) {
    static float pHist[12] = {0};
    static uint8_t pCount = 0, pIdx = 0;
    static unsigned long lastHistMs = 0;
    if (pCount == 0 || millis() - lastHistMs >= 900000UL) {
      lastHistMs = millis(); pHist[pIdx] = pMm; pIdx = (pIdx + 1) % 12;
      if (pCount < 12) pCount++;
    }
    float oldestP = (pCount < 12) ? pHist[0] : pHist[pIdx];
    float diffP = pMm - oldestP;
    if (diffP >= 1.5f) state.pressTrend = 1;
    else if (diffP <= -1.5f) state.pressTrend = -1;
    else state.pressTrend = 0;
  }
  if (cfg.sensorLightModel == 1 && bhReady) {
    sensorWire.requestFrom(0x23, (uint8_t)2);
    if (sensorWire.available() >= 2) state.homeLight = ((sensorWire.read() << 8) | sensorWire.read()) / 1.2f;
  } else if (cfg.sensorLightModel == 2 && cfg.sensorLightPin > 0 && cfg.sensorLightPin != 255) {
    state.homeLight = (analogRead(cfg.sensorLightPin) / 4095.0f) * 1000.0f;
  } else if (cfg.solarMode == 1 && cfg.solarAdcPin > 0 && cfg.solarAdcPin != 255) {
    state.homeLight = state.solarVolts * ((cfg.solarLuxMult > 0.1f) ? cfg.solarLuxMult : 200.0f);
  } else state.homeLight = NAN;
  if (cfg.sensorWindModel == 1 && cfg.sensorWindPin > 0 && cfg.sensorWindPin != 255) {
    unsigned long dt = millis() - lastWindCalcMs;
    if (dt >= 1000) {
      noInterrupts(); uint32_t pCnt = windPulseCount; windPulseCount = 0; interrupts();
      lastWindCalcMs = millis();
      float hz = (pCnt * 1000.0f) / (float)dt;
      state.homeWind = (hz > 0.0f) ? (hz * 0.667f) : 0.0f;
    }
  } else if (cfg.sensorWindModel == 2 && cfg.sensorWindPin > 0 && cfg.sensorWindPin != 255) {
    state.homeWind = (analogRead(cfg.sensorWindPin) / 4095.0f) * 30.0f;
  } else state.homeWind = NAN;
  if (cfg.sensorLiqModel == 1 && cfg.sensorLiqPin1 > 0 && cfg.sensorLiqPin2 > 0) {
    digitalWrite(cfg.sensorLiqPin1, LOW); delayMicroseconds(2);
    digitalWrite(cfg.sensorLiqPin1, HIGH); delayMicroseconds(12);
    digitalWrite(cfg.sensorLiqPin1, LOW);
    long dur = pulseIn(cfg.sensorLiqPin2, HIGH, 30000);
    if (dur > 0) {
      float distCm = (dur * 0.0343f) / 2.0f;
      float maxCm = (cfg.tankEmptyCm > 10) ? (float)cfg.tankEmptyCm : 100.0f;
      state.homeLiquid = constrain(((maxCm - distCm) / maxCm) * 100.0f, 0.0f, 100.0f);
    }
  } else if (cfg.sensorLiqModel == 2 && cfg.sensorLiqPin1 > 0 && cfg.sensorLiqPin1 != 255) {
    state.homeLiquid = (digitalRead(cfg.sensorLiqPin1) == HIGH) ? 100.0f : 0.0f;
  } else if (cfg.sensorLiqModel == 3 && cfg.sensorLiqPin1 > 0 && cfg.sensorLiqPin1 != 255) {
    state.homeLiquid = (analogRead(cfg.sensorLiqPin1) / 4095.0f) * 100.0f;
  } else state.homeLiquid = NAN;
}
static bool pcaReady = false, mcpReady = false;
static uint8_t mcpPortA = 0x00, mcpPortB = 0x00;

bool initI2cExpanders() {
  if (cfg.pca9685Enabled) {
    sensorWire.beginTransmission(0x40);
    if (sensorWire.endTransmission() == 0) {
      sensorWire.beginTransmission(0x40); sensorWire.write(0x00); sensorWire.write(0x10); sensorWire.endTransmission();
      sensorWire.beginTransmission(0x40); sensorWire.write(0xFE); sensorWire.write(6); sensorWire.endTransmission();
      sensorWire.beginTransmission(0x40); sensorWire.write(0x00); sensorWire.write(0x20); sensorWire.endTransmission();
      pcaReady = true;
    }
  }
  if (cfg.mcp23017Enabled) {
    sensorWire.beginTransmission(0x20);
    if (sensorWire.endTransmission() == 0) {
      sensorWire.beginTransmission(0x20); sensorWire.write(0x00); sensorWire.write(0xFF); sensorWire.write(0x00); sensorWire.endTransmission();
      sensorWire.beginTransmission(0x20); sensorWire.write(0x0C); sensorWire.write(0xFF); sensorWire.endTransmission();
      mcpReady = true;
    }
  }
  return (pcaReady || mcpReady);
}

bool isValidPin(uint8_t p) { return (p > 0 && p != 255); }
bool isValidGpio(uint8_t p) {
  if (p == 0 || p > 48) return false;
#if CONFIG_IDF_TARGET_ESP32S3
  if (p >= 26 && p <= 32) return false;
#endif
  return true;
}

void extAnalogWrite(uint8_t p, uint8_t val) {
  if (!isValidPin(p)) return;
  if (p >= 100 && p <= 115 && pcaReady) {
    uint8_t ch = p - 100; uint16_t off = (uint16_t)val * 16;
    sensorWire.beginTransmission(0x40);
    sensorWire.write(0x06 + 4 * ch);
    sensorWire.write(0); sensorWire.write(val >= 255 ? 0x10 : 0);
    sensorWire.write(off & 0xFF); sensorWire.write(val == 0 ? 0x10 : ((off >> 8) & 0x0F));
    sensorWire.endTransmission();
  } else if (p <= 48) { analogWrite(p, val); }
}

void extDigitalWrite(uint8_t p, bool high) {
  if (!isValidPin(p)) return;
  if (p >= 100 && p <= 115) { extAnalogWrite(p, high ? 255 : 0); }
  else if (p >= 200 && p <= 215 && mcpReady) {
    uint8_t bit = p - 200;
    if (bit < 8) { if (high) mcpPortA |= (1 << bit); else mcpPortA &= ~(1 << bit); }
    else { if (high) mcpPortB |= (1 << (bit - 8)); else mcpPortB &= ~(1 << (bit - 8)); }
    sensorWire.beginTransmission(0x20); sensorWire.write(0x12); sensorWire.write(mcpPortA); sensorWire.write(mcpPortB); sensorWire.endTransmission();
  } else if (p <= 48) { pinMode(p, OUTPUT); digitalWrite(p, high ? HIGH : LOW); }
}

bool extDigitalRead(uint8_t p) {
  if (!isValidPin(p)) return false;
  if (p >= 200 && p <= 215 && mcpReady) {
    uint8_t bit = p - 200; uint8_t reg = (bit < 8) ? 0x12 : 0x13;
    return ((i2cRead8(0x20, reg) >> (bit & 7)) & 1) != 0;
  }
  return (p <= 48) ? (digitalRead(p) == HIGH) : false;
}
int calcBatteryCurvePct(float v) {
  static const float tbl[4][11] = {
    {3.25f,3.45f,3.58f,3.66f,3.72f,3.78f,3.84f,3.92f,4.02f,4.12f,4.20f}, // 0: Li-Ion 1S
    {3.60f,3.90f,4.15f,4.35f,4.50f,4.65f,4.80f,4.95f,5.10f,5.25f,5.40f}, // 1: 2S LTO
    {3.10f,3.35f,3.50f,3.60f,3.68f,3.75f,3.82f,3.90f,4.02f,4.18f,4.35f}, // 2: 3x Ni-Cd
    {10.8f,11.3f,11.6f,11.8f,12.0f,12.15f,12.3f,12.45f,12.6f,12.75f,12.9f} // 3: Lead-Acid 12V
  };
  if (cfg.batProfile == 4) {
    float span = max(0.2f, cfg.batCustomMax - cfg.batCustomMin);
    return constrain((int)lroundf(((v - cfg.batCustomMin) / span) * 100.0f), 0, 100);
  }
  uint8_t p = (cfg.batProfile < 4) ? cfg.batProfile : 0;
  if (v <= tbl[p][0]) return 0;
  if (v >= tbl[p][10]) return 100;
  for (int i = 0; i < 10; i++) {
    if (v >= tbl[p][i] && v <= tbl[p][i + 1]) {
      float frac = (v - tbl[p][i]) / (tbl[p][i + 1] - tbl[p][i]);
      return (int)lroundf((i * 10.0f) + frac * 10.0f);
    }
  }
  return 100;
}

extern String formatDateDMY(time_t t);
extern String formatTimeHMS(time_t t);

void appendPowerLog(const String &evText) {
  if (!cfg.pwrLogEnabled) return;
  fs::FS* fs = getFlashFs();
  if (!fs) return;
  if (!fs->exists("/logs")) fs->mkdir("/logs");
  time_t loc = getActiveLocalTime();
  uint32_t keepDays = constrain((int)cfg.pwrLogDays, 1, 200);
  if (fs->exists("/logs/power_log.csv")) {
    File chk = fs->open("/logs/power_log.csv", FILE_READ);
    size_t sz = chk ? chk.size() : 0;
    if (chk) chk.close();
    if (sz > 24576) {
      File fIn = fs->open("/logs/power_log.csv", FILE_READ);
      std::vector<String> keep;
      while (fIn && fIn.available()) {
        String ln = fIn.readStringUntil('\n'); ln.trim();
        if (ln.length() < 5) continue;
        int epI = ln.indexOf(';');
        uint32_t rowEp = (epI > 0) ? (uint32_t)ln.substring(0, epI).toInt() : 0;
        if (loc > 1700000000L && rowEp > 1700000000UL && ((uint32_t)loc - rowEp) > keepDays * 86400UL) continue;
        keep.push_back(ln);
      }
      if (fIn) fIn.close();
      if (keep.size() > 180) keep.erase(keep.begin(), keep.begin() + (keep.size() - 180));
      File fOut = fs->open("/logs/power_log.csv", FILE_WRITE);
      if (fOut) { for (const auto &l : keep) fOut.println(l); fOut.close(); }
    }
  }
  File f = fs->open("/logs/power_log.csv", FILE_APPEND);
  if (!f) return;
  String upStr = String(millis() / 1000UL) + "s";
  String dtStr = (loc > 1700000000L) ? (formatDateDMY(loc) + " " + formatTimeHMS(loc) + " | " + upStr) : ("UP:" + upStr);
  String evFull = evText;
  if (evText.startsWith("Старт")) evFull += " [" + state.lastRebootReason + "]";
  f.printf("%lu;%s;%s;АКБ:%d%% (%.2fV);Solar:%d%% (%.2fV);Ext:%.2fV\n",
    (unsigned long)(loc > 1700000000L ? loc : 0), dtStr.c_str(), evFull.c_str(), state.batPct, state.batVolts, state.solarPct, state.solarVolts, state.extBatVolts);
  f.close();
}

void checkPowerLogSyncAndPeriodic() {
  static bool syncLogged = false;
  static unsigned long lastPeriodicPwrMs = 0;
  time_t loc = getActiveLocalTime();
  if (!syncLogged && loc > 1700000000L) {
    syncLogged = true;
    const char* srcNm = (state.timeSrcManual == 1 || state.timeSrcAuto == 1) ? "GPS" :
                        ((state.timeSrcManual == 2 || state.timeSrcAuto == 2) ? "NTP/Интернет" :
                        ((state.timeSrcManual == 3 || state.timeSrcAuto == 3) ? "LoRa" :
                        ((state.timeSrcManual == 4) ? "Браузер" : "RTC/Память")));
    appendPowerLog("Синхронизировано время (" + String(srcNm) + ")");
  }
  if (cfg.pwrLogMin > 0 && (millis() - lastPeriodicPwrMs >= (unsigned long)cfg.pwrLogMin * 60000UL)) {
    lastPeriodicPwrMs = millis();
    appendPowerLog("Телеметрия (" + String(cfg.pwrLogMin) + " мин)");
  }
}

void readPowerSensors() {
  if (isValidPin(cfg.batAdcPin)) {
    if (cfg.batAdcPin == 1) { pinMode(37, OUTPUT); digitalWrite(37, HIGH); delay(12); }
    uint32_t mvSum = 0;
    for (int k = 0; k < 4; k++) { mvSum += analogReadMilliVolts(cfg.batAdcPin); delayMicroseconds(250); }
    uint32_t mv = mvSum / 4;
    if (cfg.batAdcPin == 1) {
      // На части ревизий Heltec V4/V3 ключ делителя активен по LOW — перепроверяем, если замер по HIGH дал 0
      if (mv < 450) { digitalWrite(37, LOW); delay(12); mv = analogReadMilliVolts(cfg.batAdcPin); }
      digitalWrite(37, LOW);
    }
    state.batVolts = (mv / 1000.0f) * cfg.batDivMult;
    state.batPct = (state.batVolts > 2.2f) ? calcBatteryCurvePct(state.batVolts) : -1;
  } else { state.batVolts = 0.0f; state.batPct = -1; }
  if (isValidPin(cfg.solarAdcPin)) {
    uint32_t smv = analogReadMilliVolts(cfg.solarAdcPin);
    state.solarVolts = (smv / 1000.0f) * 2.0f;
    float maxV = (cfg.solarMaxV > 1.0f) ? cfg.solarMaxV : 6.0f;
    state.solarPct = constrain((int)lroundf((state.solarVolts / maxV) * 100.0f), 0, 100);
    if (cfg.solarMode == 1) state.homeLight = state.solarVolts * ((cfg.solarLuxMult > 0.1f) ? cfg.solarLuxMult : 200.0f);
  } else { state.solarVolts = 0.0f; state.solarPct = -1; }
  if (isValidPin(cfg.usbDetectPin)) state.usbPresent = extDigitalRead(cfg.usbDetectPin);
  else if (state.batPct < 0) state.usbPresent = true;
  else state.usbPresent = (cfg.batProfile == 3) ? (state.batVolts >= 13.3f) : (state.batVolts >= 4.10f);
  if (cfg.extBatEnabled && isValidPin(cfg.extBatAdcPin)) {
    uint32_t emv = analogReadMilliVolts(cfg.extBatAdcPin);
    state.extBatVolts = (emv / 1000.0f) * cfg.extBatDivMult;
  } else {
    state.extBatVolts = 0.0f;
  }
  bool solChg = (state.solarVolts > state.batVolts + 0.3f) || (cfg.batProfile == 3 && state.batVolts >= 13.2f);
  state.batCharging = (state.batPct >= 0 && state.batPct < 98 && (state.usbPresent || solChg));

  static bool pwrInitDone = false;
  static int lastLoggedBatStep = -1;
  static bool prevSolarOn = false;
  bool extNow = state.usbPresent || solChg || (state.extBatVolts > 5.0f);
  if (!pwrInitDone) {
    pwrInitDone = true;
    state.prevExtPwrPresent = extNow;
    prevSolarOn = solChg;
    if (!extNow && state.batPct >= 0) state.batDischStartMs = millis();
    if (state.batPct >= 0) lastLoggedBatStep = state.batPct / 10;
    appendPowerLog(extNow ? "Старт от внешнего питания" : "Старт от АКБ");
  } else {
    if (extNow != state.prevExtPwrPresent) {
      state.prevExtPwrPresent = extNow;
      if (!extNow) {
        state.batDischStartMs = millis();
        appendPowerLog("Отключена зарядка (работа от АКБ)");
      } else {
        unsigned long mins = (state.batDischStartMs > 0) ? ((millis() - state.batDischStartMs) / 60000UL) : 0;
        state.batDischStartMs = 0;
        appendPowerLog("Подключена зарядка (от АКБ: " + String(mins) + " мин)");
      }
    }
    if (solChg != prevSolarOn) {
      prevSolarOn = solChg;
      appendPowerLog(solChg ? "Солнечная панель: заряд активен" : "Солнечная панель: нет заряда");
    }
    if (state.batPct >= 0 && (state.batPct / 10) != lastLoggedBatStep) {
      lastLoggedBatStep = state.batPct / 10;
      appendPowerLog(state.batCharging ? ("Заряд АКБ: " + String(state.batPct) + "%") : ("Разряд АКБ: " + String(state.batPct) + "%"));
    }
  }
  checkPowerLogSyncAndPeriodic();
}

void setRelayChannel(uint8_t ch, bool on) {
  if (ch >= 8 || !isValidPin(cfg.relayPins[ch])) return;
  bool lvl = cfg.relayInv[ch] ? !on : on;
  extDigitalWrite(cfg.relayPins[ch], lvl);
  state.relayStates[ch] = on;
  if (ch == 0) state.relay1State = on;
  if (ch == 1) state.relay2State = on;
  if (on && cfg.relayModes[ch] > 0) {
    uint32_t pulseMs = (cfg.relayModes[ch] == 1) ? 500UL : ((cfg.relayModes[ch] == 2) ? 1000UL : 2000UL);
    state.relayPulseEndMs[ch] = millis() + pulseMs;
  } else state.relayPulseEndMs[ch] = 0;
}

void setRelayState(int id, bool on) {
  if (id >= 1 && id <= 8) setRelayChannel((uint8_t)(id - 1), on);
}

void updateRelays() {
  for (uint8_t i = 0; i < 8; i++) {
    if (state.relayPulseEndMs[i] > 0 && millis() >= state.relayPulseEndMs[i]) {
      setRelayChannel(i, false);
    }
  }
}
void startTimerSec(uint32_t sec) { state.timerRemainingSec = sec; state.timerRunning = (sec > 0); state.timerRinging = false; }
void stopTimer() { state.timerRunning = false; state.timerRemainingSec = 0; state.timerRinging = false; }
uint8_t getLedPwmLevel(bool isErrorState) {
  int pct = isErrorState ? cfg.ledErrPct : cfg.ledNormPct;
  time_t loc = getActiveLocalTime();
  if (loc > 0) {
    struct tm ti; gmtime_r(&loc, &ti);
    if (ti.tm_hour >= 23 || ti.tm_hour < 6) pct = (pct * cfg.nightDimPct) / 100;
  }
  return (uint8_t)constrain((pct * 255) / 100, 5, 255);
}
static unsigned long ledTestUntilMs = 0;

void writeSingleLedPwm(uint8_t pin, bool on, bool isErr, uint8_t customLevel = 0) {
  if (!isValidPin(pin)) return;
  uint8_t pwm = (customLevel > 0) ? customLevel : (on ? getLedPwmLevel(isErr) : 0);
  extAnalogWrite(pin, pwm);
}

void writeRgbColor(uint8_t r, uint8_t g, uint8_t b, bool isErr = false, bool rawFull = false) {
  if (cfg.rgbMode == 0) return;
  if (!rawFull) {
    uint8_t scale = getLedPwmLevel(isErr);
    r = (uint8_t)((r * scale) / 255); g = (uint8_t)((g * scale) / 255); b = (uint8_t)((b * scale) / 255);
  }
  bool inv = (cfg.rgbMode == 2);
  if (isValidPin(cfg.rgbRPin)) extAnalogWrite(cfg.rgbRPin, inv ? (255 - r) : r);
  if (isValidPin(cfg.rgbGPin)) extAnalogWrite(cfg.rgbGPin, inv ? (255 - g) : g);
  if (isValidPin(cfg.rgbBPin)) extAnalogWrite(cfg.rgbBPin, inv ? (255 - b) : b);
}

void updateAiRgbBar(unsigned long now, bool isErr) {
  if (state.alarmRinging || state.timerRinging) {
    bool ph = ((now / 180UL) % 2 == 0);
    writeRgbColor(255, ph ? 0 : 120, 0, true);
  } else if (state.voiceListening) {
    uint8_t step = (now / 450UL) % 4;
    if (step == 0) writeRgbColor(30, 110, 255, false);
    else if (step == 1) writeRgbColor(240, 50, 40, false);
    else if (step == 2) writeRgbColor(250, 190, 10, false);
    else writeRgbColor(30, 210, 90, false);
  } else if (state.pcOnline && state.runtimeAiName.length() > 0) {
    uint8_t breath = (uint8_t)(25 + 45 * (0.5f + 0.5f * sinf(now / 700.0f)));
    writeRgbColor(0, breath, (uint8_t)(breath * 2), isErr);
  } else {
    writeRgbColor(0, 0, 0, isErr);
  }
}
void startAllLedsTest() { ledTestUntilMs = millis() + 14000UL; }

void updateStatusLeds() {
  unsigned long now = millis();
  if (cfg.cleanBootMode) {
    bool cliOk = (cfg.radio24Mode == 0 && (WiFi.status() == WL_CONNECTED || WiFi.softAPgetStationNum() > 0)) ||
                 (cfg.radio24Mode == 1 && state.bleClientConnected);
    if (!cliOk) {
      uint8_t lp = isValidPin(cfg.ledLoraPin) ? cfg.ledLoraPin : getBoardDiagLedPin();
      bool radioOk = (cfg.radio24Mode == 0 && state.hasHwWifi) || (cfg.radio24Mode == 1 && state.hasHwBle);
      bool on = false;
      if (!radioOk) on = (((now / 166UL) % 2) == 0);
      else if (cfg.radio24Mode == 0) on = ((now % 2120UL) < 120UL);
      else { uint32_t m = now % 2380UL; on = (m < 120UL) || (m >= 260UL && m < 380UL); }
      extAnalogWrite(lp, on ? 160 : 0);
      return;
    }
  }
  if (ledTestUntilMs > now) {

    unsigned long el = 14000UL - (ledTestUntilMs - now);
    uint8_t allPins[12] = { cfg.ledLoraPin, cfg.ledMqttPin, cfg.ledWifiPin, cfg.ledBlePin, cfg.ledGpsPin, cfg.ledUsbPin, cfg.ledChgPin, cfg.ledBatPin, cfg.ledAlarmPin, cfg.ledTimerPin, cfg.ledAiPin, cfg.ledNetPin };
    if (el < 4000UL) {
      for (int i = 0; i < 12; i++) writeSingleLedPwm(allPins[i], true, false, 255);
      writeRgbColor(255, 255, 255, false, true);
    } else if (el < 7500UL) {
      int active = (el / 120UL) % 12;
      for (int i = 0; i < 12; i++) writeSingleLedPwm(allPins[i], i == active, false, 255);
      uint8_t st = (el / 250UL) % 3;
      writeRgbColor(st == 0 ? 255 : 0, st == 1 ? 255 : 0, st == 2 ? 255 : 0, false, true);
    } else if (el < 10500UL) {
      for (int i = 0; i < 12; i++) writeSingleLedPwm(allPins[i], true, false, 128);
      writeRgbColor(128, 128, 128, false, true);
    } else {
      int active = 11 - ((el / 120UL) % 12);
      for (int i = 0; i < 12; i++) writeSingleLedPwm(allPins[i], i == active, false, 255);
      writeRgbColor(0, 180, 255, false, true);
    }
    return;
  }
  bool fastBlink = ((now / 150UL) % 2 == 0);
  int dt = state.diagLedTarget; bool de = state.diagLedIsErr;
  uint8_t p1[14] = { cfg.ledLoraPin, cfg.ledMqttPin, cfg.ledWifiPin, cfg.ledBlePin, cfg.ledGpsPin, cfg.ledUsbPin, cfg.ledChgPin, cfg.ledBatPin, cfg.ledAlarmPin, cfg.ledTimerPin, cfg.ledAiPin, cfg.ledNetPin, cfg.ledExtBatPin, cfg.ledSolarPin };
  auto setInd = [&](int idx, uint8_t cSt, bool isErr, uint8_t customPwm = 0) {
    uint8_t rPin = p1[idx], gPin = cfg.ledPin2[idx], pol = cfg.ledPol[idx];
    if (!isValidPin(rPin)) return;
    if (pol == 0 || !isValidPin(gPin)) { writeSingleLedPwm(rPin, cSt > 0, isErr, customPwm); return; }
    uint8_t pwm = (customPwm > 0) ? customPwm : getLedPwmLevel(isErr);
    if (pol == 1) { extAnalogWrite(rPin, cSt == 1 ? pwm : 0); extAnalogWrite(gPin, cSt == 2 ? pwm : 0); }
    else if (pol == 2) { extAnalogWrite(rPin, cSt == 1 ? (255 - pwm) : 255); extAnalogWrite(gPin, cSt == 2 ? (255 - pwm) : 255); }
    else {
      if (cSt == 1) { extDigitalWrite(gPin, false); extAnalogWrite(rPin, pwm); }
      else if (cSt == 2) { extDigitalWrite(rPin, false); extAnalogWrite(gPin, pwm); }
      else { extDigitalWrite(rPin, false); extDigitalWrite(gPin, false); }
    }
  };
  bool loraErr = (dt == 3 && de), loraTx = (now < state.ledLoraTxFlashUntil), loraRx = (now < state.ledLoraFlashUntil);
  setInd(0, (loraErr || loraTx) ? 1 : (loraRx ? 2 : 0), loraErr);
  setInd(1, (dt == 4 && de) ? 1 : (state.mqttConnected ? 2 : 0), (dt == 4 && de));
  bool wfOn = (cfg.radio24Mode == 0) && ((WiFi.status() == WL_CONNECTED) || ((now % 2000UL) < 80UL));
  setInd(2, (dt == 0 && de) ? 1 : (wfOn ? 2 : 0), (dt == 0 && de));
  bool bleOn = (cfg.radio24Mode == 1) && (((now % 1500UL) < 90UL) || (((now % 1500UL) >= 200UL) && ((now % 1500UL) < 290UL)));
  setInd(3, bleOn ? 2 : 0, false);
  setInd(4, (dt == 1 && de) ? 1 : (state.gpsHasFix ? 2 : 0), (dt == 1 && de));
  bool usbDataActive = state.usbPresent && (Serial || state.pcOnline);
  setInd(5, !state.usbPresent ? 0 : (usbDataActive ? 2 : 1), false);
  uint8_t chgPwm = state.batCharging ? (uint8_t)(40 + 200 * (0.5f + 0.5f * sinf(now / 600.0f))) : 0;
  uint8_t chgSt = (state.batPct < 0 && state.batVolts < 0.5f) ? 0 : (state.batCharging ? 1 : (state.batPct >= 98 ? 2 : 0));
  setInd(6, chgSt, false, state.batCharging ? chgPwm : 0);
  uint8_t batSt = 0; bool batErr = false;
  if (state.batPct >= 0) {
    if (state.batPct <= 10) { batSt = ((now / 300UL) % 2 == 0) ? 1 : 0; batErr = true; }
    else if (state.batPct <= 20) { batSt = ((now / 450UL) % 2 == 0) ? 2 : 0; batErr = true; }
    else batSt = 2;
  }
  setInd(7, batSt, batErr);
  setInd(8, state.alarmRinging ? (fastBlink ? 1 : 0) : (cfg.alarmEnabled ? 2 : 0), state.alarmRinging);
  setInd(9, state.timerRinging ? (fastBlink ? 1 : 0) : (state.timerRunning ? 2 : 0), state.timerRinging);
  bool aiConn = (state.pcOnline && state.runtimeAiName.length() > 0);
  setInd(10, aiConn ? 2 : 1, (dt == 7 && de) || !aiConn);
  setInd(11, (dt == 2 && de) ? 1 : (state.netTimeSynced ? 2 : 0), (dt == 2 && de));
  uint8_t ebSt = (cfg.extBatEnabled && state.extBatVolts > 1.0f) ? (state.extBatVolts < 11.2f ? (((now / 350UL) % 2 == 0) ? 1 : 0) : 2) : 0;
  setInd(12, ebSt, ebSt == 1);
  uint8_t solSt = (state.solarPct > 5) ? ((cfg.solarMode == 1 || state.solarPct >= 50) ? 2 : 1) : 0;
  setInd(13, solSt, false);
  updateAiRgbBar(now, de);
}
void initSensorsAndGps() {
  if (cfg.btnPin != 255) {
    pinMode(cfg.btnPin, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(cfg.btnPin), onButtonIsr, CHANGE);
  }
  uint8_t extraBtns[4] = { cfg.launcherBtnPin, cfg.menuBtnPin, cfg.upBtnPin, cfg.downBtnPin };
  for (int i = 0; i < 4; i++) {
    if (isValidGpio(extraBtns[i]) && extraBtns[i] != cfg.btnPin) pinMode(extraBtns[i], INPUT_PULLUP);
  }
  if (isValidGpio(cfg.prgExtPin) && cfg.prgExtPin != cfg.btnPin) pinMode(cfg.prgExtPin, INPUT_PULLUP);


  if (cfg.touchType == 1 && cfg.touchPin1 > 0 && cfg.touchPin1 != 255) {
    pinMode(cfg.touchPin1, OUTPUT); digitalWrite(cfg.touchPin1, HIGH);
  }
  if (isValidGpio(cfg.usbDetectPin)) pinMode(cfg.usbDetectPin, INPUT);
  if (isValidGpio(cfg.buzzerPin)) { pinMode(cfg.buzzerPin, OUTPUT); digitalWrite(cfg.buzzerPin, LOW); }
  uint8_t singleLeds[] = { cfg.ledLoraPin, cfg.ledTimerPin, cfg.ledTempPin, cfg.ledAlarmPin, cfg.ledNet24Pin, cfg.ledGpsPin, cfg.ledMqttPin };
  for (int i = 0; i < 7; i++) { if (isValidGpio(singleLeds[i])) { pinMode(singleLeds[i], OUTPUT); analogWrite(singleLeds[i], 0); } }
  if (cfg.rgbMode > 0) {
    if (isValidGpio(cfg.rgbRPin)) pinMode(cfg.rgbRPin, OUTPUT);
    if (isValidGpio(cfg.rgbGPin)) pinMode(cfg.rgbGPin, OUTPUT);
    if (isValidGpio(cfg.rgbBPin)) pinMode(cfg.rgbBPin, OUTPUT);
    writeRgbColor(0, 0, 0);
  }
  if (isValidPin(cfg.sensorSdaPin) && isValidPin(cfg.sensorSclPin)) {
    sensorWire.begin(cfg.sensorSdaPin, cfg.sensorSclPin);
    initI2cExpanders();
    bmeReady = initBmeBmp280(); ahtReady = initAhtSensor(); shtReady = initSht31Sensor(); bhReady = initBh1750Sensor();
    magReady = initCompassSensor();
    sensorWire.beginTransmission(0x68);
    state.ds3231Present = (sensorWire.endTransmission() == 0);
  }

  if (cfg.sensorWindModel == 1 && isValidGpio(cfg.sensorWindPin)) {
    pinMode(cfg.sensorWindPin, INPUT_PULLUP); lastWindCalcMs = millis();
    attachInterrupt(digitalPinToInterrupt(cfg.sensorWindPin), onWindPulseIsr, FALLING);
  }
  if (cfg.sensorLiqModel == 1 && isValidGpio(cfg.sensorLiqPin1) && isValidGpio(cfg.sensorLiqPin2)) {
    pinMode(cfg.sensorLiqPin1, OUTPUT); digitalWrite(cfg.sensorLiqPin1, LOW); pinMode(cfg.sensorLiqPin2, INPUT);
  } else if (cfg.sensorLiqModel == 2 && isValidGpio(cfg.sensorLiqPin1)) pinMode(cfg.sensorLiqPin1, INPUT_PULLUP);
  readLocalWeatherSensors(); readPowerSensors();
  if (cfg.gpsEnabled && isValidGpio(cfg.gpsPwrPin)) {
    pinMode(cfg.gpsPwrPin, OUTPUT); digitalWrite(cfg.gpsPwrPin, LOW);
    gpsSerial.begin(cfg.gpsBaud, SERIAL_8N1, cfg.gpsRxPin, cfg.gpsTxPin);
  }
  if (cfg.coordSource == 2) { state.curLat = cfg.fixedLat; state.curLon = cfg.fixedLon; state.curAlt = cfg.fixedAlt; }
}
void showOsdPopup(uint8_t tp, const String &txt, uint32_t ms = 2200) {
  state.osdType = tp; state.osdText = txt; state.osdUntil = millis() + ms;
}
uint8_t getMenuCount() {
  if (state.menuLevel == 0) return 7;
  if (state.menuLevel == 1) return (state.menuSub == 1 || state.menuSub == 5) ? 6 : ((state.menuSub == 4) ? 3 : 4);
  return (state.menuSub == 0) ? 6 : ((state.menuSub == 1) ? 3 : 6);
}

void adjustManualDateTime(uint8_t field) {
  time_t loc = getActiveLocalTime(); if (loc < 1700000000L) loc = 1767225600L;
  struct tm ti; gmtime_r(&loc, &ti);
  if (field == 1) ti.tm_hour = (ti.tm_hour + 1) % 24;
  else if (field == 2) ti.tm_min = (ti.tm_min + 1) % 60;
  else if (field == 3) ti.tm_mday = (ti.tm_mday % 31) + 1;
  else if (field == 4) ti.tm_mon = (ti.tm_mon + 1) % 12;
  else if (field == 5) ti.tm_year = (ti.tm_year >= 135) ? 125 : (ti.tm_year + 1);
  time_t newUtc = mktime(&ti) - cfg.gmtOffsetSec;
  struct timeval tv = { .tv_sec = newUtc, .tv_usec = 0 }; settimeofday(&tv, nullptr);
}
void execMenuAction() {
  uint8_t lv = state.menuLevel, sb = state.menuSub, ix = state.menuIdx;
   if (lv == 0) {
    if (ix == 0) state.menuOpen = false;
    else if (ix == 6) { state.menuOpen = false; state.rebootRequested = true; }
    else { state.menuLevel = 1; state.menuSub = ix; state.menuIdx = 0; }
  }

 else if (lv == 1) {
    if (ix == 0) { state.menuLevel = 0; state.menuIdx = sb; }
    else if (sb == 1) {
      if (ix <= 3) { uint8_t m = ix - 1; cfg.radio24Mode = m; state.menuOpen = false; showOsdPopup(6, m == 0 ? "Wi-Fi ВКЛ" : (m == 1 ? "BLE ВКЛ" : "2.4G ВЫКЛ"), 1800); state.rebootAtMs = millis() + 1600UL; }
      else if (ix == 4) { extern void startManualApMode(); state.menuOpen = false; startManualApMode(); showOsdPopup(6, "AP: 192.168.4.1", 3500); }
      else { extern void startWpsPbc(); state.menuOpen = false; startWpsPbc(); showOsdPopup(6, "WPS ПОИСК 2 МИН...", 4000); }
    }
    else if (sb == 2) { state.menuLevel = 2; state.menuSub = ix - 1; state.menuIdx = 0; }
    else if (sb == 3) {
      if (ix == 1) { uint8_t b = (cfg.internalOledBrightness < 64) ? 64 : ((cfg.internalOledBrightness < 128) ? 128 : ((cfg.internalOledBrightness < 200) ? 200 : 255)); if (cfg.internalOledBrightness >= 250) b = 30; cfg.internalOledBrightness = b; cfg.extDispBrightness = b; state.brightnessDirty = true; saveConfig(); }
      else if (ix == 2) { cfg.invertDisplay = !cfg.invertDisplay; saveConfig(); }
      else if (ix == 3) { cfg.manualCarousel = !cfg.manualCarousel; saveConfig(); }
    } else if (sb == 4) {
      if (ix == 1) { state.menuOpen = false; triggerJarvisWake(); }
      else if (ix == 2) { cfg.forwardLoraToVoice = !cfg.forwardLoraToVoice; saveConfig(); }
    }
  } else if (lv == 2) {
    if (ix == 0) { state.menuLevel = 1; state.menuIdx = sb + 1; state.menuSub = 2; }
    else if (sb == 0) {
      if (ix == 1) { if (state.timerRunning) stopTimer(); else startTimerSec(max((uint32_t)60, state.timerRemainingSec)); }
      else if (ix == 2) { stopTimer(); state.timerRemainingSec = 0; }
      else if (ix == 3) { state.timerRemainingSec += 60; }
      else if (ix == 4) { state.timerRemainingSec += 300; }
      else if (ix == 5) { state.timerRemainingSec += 3600; }
    } else if (sb == 1) {
      if (ix == 1) { cfg.alarmHour = (cfg.alarmHour + 1) % 24; saveConfig(); }
      else if (ix == 2) { cfg.alarmMin = (cfg.alarmMin + 5) % 60; saveConfig(); }
    } else if (sb == 2) { adjustManualDateTime(ix); }
  }
}
void execLauncherIcon(uint8_t idx) {
  state.launcherLastActMs = millis();
  if (idx == 0) { state.launcherActive = false; state.menuOpen = true; state.menuLevel = 1; state.menuSub = 1; state.menuIdx = 0; state.menuLastActMs = millis(); }
  else if (idx == 1) { state.launcherActive = false; state.menuOpen = true; state.menuLevel = 2; state.menuSub = 0; state.menuIdx = 0; state.menuLastActMs = millis(); }
  else if (idx == 2) { state.launcherActive = false; state.menuOpen = true; state.menuLevel = 2; state.menuSub = 1; state.menuIdx = 0; state.menuLastActMs = millis(); }
  else if (idx == 3) { state.launcherActive = false; state.menuOpen = true; state.menuLevel = 2; state.menuSub = 2; state.menuIdx = 0; state.menuLastActMs = millis(); }
  else if (idx == 4) { uint8_t b = (cfg.internalOledBrightness < 64) ? 64 : ((cfg.internalOledBrightness < 128) ? 128 : ((cfg.internalOledBrightness < 200) ? 200 : 255)); if (cfg.internalOledBrightness >= 250) b = 30; cfg.internalOledBrightness = b; cfg.extDispBrightness = b; state.brightnessDirty = true; saveConfig(); }
  else if (idx == 5) { cfg.invertDisplay = !cfg.invertDisplay; saveConfig(); }
  else if (idx == 6) { cfg.manualCarousel = !cfg.manualCarousel; saveConfig(); }
  else if (idx == 7) { state.launcherActive = false; triggerJarvisWake(); }
  else if (idx == 8) { setRelayState(1, !state.relay1State); }
}

bool readTouchCell(uint8_t &outCell) {
  if (cfg.touchType == 0) return false;
  int rawX = -1, rawY = -1;
  if (cfg.touchType == 1 && cfg.touchPin1 > 0 && cfg.touchPin1 != 255) {
    if (cfg.touchPin2 > 0 && cfg.touchPin2 != 255 && digitalRead(cfg.touchPin2) == HIGH) return false;
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    digitalWrite(cfg.touchPin1, LOW);
    SPI.transfer(0xB1); int z1 = SPI.transfer16(0) >> 3;
    if (z1 > 120) { SPI.transfer(0xD0); rawX = SPI.transfer16(0) >> 3; SPI.transfer(0x90); rawY = SPI.transfer16(0) >> 3; }
    digitalWrite(cfg.touchPin1, HIGH);
    SPI.endTransaction();
  } else if (cfg.touchType == 2 && cfg.touchPin1 > 0 && cfg.touchPin2 > 0 && cfg.touchPin3 > 0 && cfg.touchPin4 > 0) {
    pinMode(cfg.touchPin1, OUTPUT); digitalWrite(cfg.touchPin1, HIGH);
    pinMode(cfg.touchPin3, OUTPUT); digitalWrite(cfg.touchPin3, LOW);
    pinMode(cfg.touchPin2, INPUT); pinMode(cfg.touchPin4, INPUT);
    int rx = analogRead(cfg.touchPin2);
    pinMode(cfg.touchPin2, OUTPUT); digitalWrite(cfg.touchPin2, HIGH);
    pinMode(cfg.touchPin4, OUTPUT); digitalWrite(cfg.touchPin4, LOW);
    pinMode(cfg.touchPin1, INPUT); pinMode(cfg.touchPin3, INPUT);
    int ry = analogRead(cfg.touchPin1);
    if (rx > 250 && rx < 3850 && ry > 250 && ry < 3850) { rawX = rx; rawY = ry; }
  }
  if (rawX < 0 || rawY < 0) return false;
  int nx = constrain(map(rawX, 300, 3800, 0, 100), 0, 99), ny = constrain(map(rawY, 300, 3800, 0, 100), 0, 99);
  if (cfg.touchRot == 1) { int t = nx; nx = 99 - ny; ny = t; }
  else if (cfg.touchRot == 2) { nx = 99 - nx; ny = 99 - ny; }
  else if (cfg.touchRot == 3) { int t = nx; nx = ny; ny = 99 - t; }
  outCell = (ny / 34) * 3 + (nx / 34);
  return (outCell < 9);
}

bool readBtnActive(uint8_t p) {
  if (!isValidPin(p)) return false;
  if (p >= 200 && p <= 215) return !extDigitalRead(p);
  return (p <= 48) ? (digitalRead(p) == LOW) : false;
}

void adjustVolumeStep(int delta) {
  state.volOsdUntilMs = millis() + 60000UL;
  if (state.volOsdMode == 0) {
    cfg.audioVolPct = (uint8_t)constrain((int)cfg.audioVolPct + delta, 0, 100);
  } else {
    uint8_t* ch[4] = { &cfg.volAlarmPct, &cfg.volSysPct, &cfg.volAiPct, &cfg.volMusicPct };
    *ch[state.volOsdChan & 3] = (uint8_t)constrain((int)(*ch[state.volOsdChan & 3]) + delta, 0, 100);
  }
}

void updateUiInputsFast() {
  if (state.menuOpen && (millis() - state.menuLastActMs > 20000UL)) state.menuOpen = false;
  if (state.launcherActive && (millis() - state.launcherLastActMs > 30000UL)) state.launcherActive = false;
  if (state.volOsdUntilMs > 0 && millis() >= state.volOsdUntilMs) { state.volOsdUntilMs = 0; state.volOsdMode = 0; saveConfig(); }

  bool prgNow = readBtnActive(cfg.btnPin) || readBtnActive(cfg.prgExtPin);
  bool lncNow = readBtnActive(cfg.launcherBtnPin);
  static unsigned long bootResetHoldMs = 0, comboResetHoldMs = 0;
  if (millis() < 12000UL && prgNow && !lncNow) {
    if (bootResetHoldMs == 0) bootResetHoldMs = millis();
    else if (millis() - bootResetHoldMs >= 5000UL) { bootResetHoldMs = 0; applySerialCleanBoot(); }
  } else bootResetHoldMs = 0;
  if (prgNow && lncNow) {
    if (comboResetHoldMs == 0) comboResetHoldMs = millis();
    else if (millis() - comboResetHoldMs >= 5000UL) { comboResetHoldMs = 0; applySerialCleanBoot(); }
  } else comboResetHoldMs = 0;

  if (cfg.btn5Mode) {
    static unsigned long t5[5] = {0};
    bool st5[5] = { prgNow, lncNow, readBtnActive(cfg.menuBtnPin), readBtnActive(cfg.upBtnPin), readBtnActive(cfg.downBtnPin) };
    for (int i = 0; i < 5; i++) {
      if (st5[i] && t5[i] == 0) t5[i] = millis();
      else if (!st5[i] && t5[i] > 0) {
        unsigned long dur = millis() - t5[i]; t5[i] = 0;
        if (dur < 35) continue;
        state.menuLastActMs = millis();
        if (i == 0) {
          if (cfg.cleanBootMode && dur >= 1700) { switchCleanBootRadio(); }
          else if (state.volOsdUntilMs > millis()) { state.volOsdUntilMs = 0; state.volOsdMode = 0; saveConfig(); }
          else if (state.menuOpen) { if (state.menuLevel > 0) { state.menuLevel--; state.menuIdx = 0; } else state.menuOpen = false; }
          else if (state.launcherActive) { state.launcherActive = false; }
          else state.nextSlideRequested = true;
        } else if (i == 1) {
          if (state.volOsdUntilMs > millis()) { state.volOsdUntilMs = 0; state.volOsdMode = 1; state.volOsdChan = (state.volOsdChan + 1) % 4; state.volOsdUntilMs = millis() + 60000UL; }
          else if (state.menuOpen) execMenuAction();
          else if (state.launcherActive) execLauncherIcon(state.launcherIdx);
          else { state.launcherActive = true; state.launcherIdx = 0; state.launcherLastActMs = millis(); }
        } else if (i == 2) {
          state.menuOpen = !state.menuOpen; state.menuLevel = 0; state.menuSub = 0; state.menuIdx = 0;
        } else if (i == 3 || i == 4) {
          int dir = (i == 3) ? -1 : 1;
          if (state.menuOpen) { uint8_t mc = getMenuCount(); state.menuIdx = (state.menuIdx + mc + dir) % mc; }
          else if (state.launcherActive) { state.launcherIdx = (state.launcherIdx + 9 + dir) % 9; state.launcherLastActMs = millis(); }
          else adjustVolumeStep(i == 3 ? 5 : -5);
        }
      }
    }
  }


  static unsigned long lastTouchMs = 0; uint8_t tCell = 0;
  if (millis() - lastTouchMs > 350 && readTouchCell(tCell)) {
    lastTouchMs = millis(); state.launcherLastActMs = millis();
    if (!state.launcherActive) { state.launcherActive = true; state.launcherIdx = tCell; }
    else { state.launcherIdx = tCell; execLauncherIcon(tCell); }
  }
  if (cfg.launcherBtnPin > 0 && cfg.launcherBtnPin != 255 && cfg.launcherBtnPin != cfg.btnPin) {
    static unsigned long lBtnDown = 0, lLastUp = 0; static bool lBtnHeld = false; static uint8_t lClicks = 0;
    bool pr = (digitalRead(cfg.launcherBtnPin) == LOW);
    if (pr && lBtnDown == 0) { lBtnDown = millis(); lBtnHeld = false; }
    else if (pr && !lBtnHeld && (millis() - lBtnDown >= 1800)) { lBtnHeld = true; lClicks = 0; if (state.launcherActive) execLauncherIcon(state.launcherIdx); else { state.launcherActive = true; state.launcherLastActMs = millis(); } }
    else if (!pr && lBtnDown > 0) {
      if (!lBtnHeld && (millis() - lBtnDown > 35)) { lClicks++; lLastUp = millis(); }
      lBtnDown = 0;
    }
    if (lClicks > 0 && (millis() - lLastUp > 420)) {
      uint8_t c = lClicks; lClicks = 0; state.launcherLastActMs = millis();
      if (c >= 3) {
        const uint16_t sc[5] = {100, 500, 1000, 5000, 15000};
        int idx = 0; for (int i = 0; i < 5; i++) if (cfg.radarScaleM == sc[i]) idx = i;
        cfg.radarScaleM = sc[(idx + 1) % 5]; saveConfig();
        showOsdPopup(2, "МАСШТАБ: " + (cfg.radarScaleM >= 1000 ? String(cfg.radarScaleM / 1000) + " КМ" : String(cfg.radarScaleM) + " М"), 1500);
      } else {
        if (!state.launcherActive) state.launcherActive = true;
        else state.launcherIdx = (state.launcherIdx + 1) % 9;
      }
    }
  }

  if (cfg.btn5Mode) { irqDownMs = 0; irqClickCount = 0; }
  if (irqDownMs > 0 && (millis() - irqDownMs >= 1800)) {
    irqDownMs = 0; irqClickCount = 0; state.menuLastActMs = millis();
    if (cfg.cleanBootMode) { switchCleanBootRadio(); return; }
    if (state.launcherActive) execLauncherIcon(state.launcherIdx);
    else if (!state.menuOpen) { state.menuOpen = true; state.menuLevel = 0; state.menuSub = 0; state.menuIdx = 0; }
    else execMenuAction();
  }
  if (irqClickCount > 0 && (millis() - irqLastUpMs > 450)) {
    uint8_t clicks = irqClickCount; irqClickCount = 0; state.menuLastActMs = millis();
    bool screenWasSleeping = state.oledManualSleep || (cfg.intOledSleepMode == 1 && millis() >= state.intOledWakeUntilMs && !state.menuOpen);
    if (screenWasSleeping) {
      state.oledManualSleep = false;
      state.intOledWakeUntilMs = millis() + 30000UL;
      return;
    }
    if (state.alarmRinging || state.timerRinging) { state.alarmRinging = false; stopTimer(); }
    else if (state.launcherActive) { state.launcherLastActMs = millis(); state.launcherIdx = (state.launcherIdx + 1) % 9; }
    else if (state.menuOpen) { state.menuIdx = (state.menuIdx + 1) % getMenuCount(); }
    else if (clicks == 1) { state.nextSlideRequested = true; }
    else if (clicks == 2) { if (state.chatSlideActive) { state.unreadMeshMsg = false; showOsdPopup(2, "ПРОЧИТАНО"); } else { triggerNodeScan(); showOsdPopup(2, "ПОИСК НОД..."); } }
    else if (clicks == 3) { uint8_t b = (cfg.internalOledBrightness < 64) ? 64 : ((cfg.internalOledBrightness < 128) ? 128 : ((cfg.internalOledBrightness < 200) ? 200 : 255)); if (cfg.internalOledBrightness >= 250) b = 30; cfg.internalOledBrightness = b; cfg.extDispBrightness = b; state.brightnessDirty = true; saveConfig(); showOsdPopup(3, "ЯРКОСТЬ: " + String((b * 100) / 255) + "%"); }
    else if (clicks == 4) { cfg.alarmEnabled = !cfg.alarmEnabled; saveConfig(); showOsdPopup(4, cfg.alarmEnabled ? "БУДИЛЬНИК: ВКЛ" : "БУДИЛЬНИК: ВЫКЛ"); }
    else if (clicks == 5) { state.oledManualSleep = true; state.intOledWakeUntilMs = 0; }
    else if (clicks == 6) { cfg.radio24Mode = (cfg.radio24Mode + 1) % 3; showOsdPopup(6, cfg.radio24Mode == 0 ? "Wi-Fi ВКЛ" : (cfg.radio24Mode == 1 ? "BLE ВКЛ" : "2.4G ВЫКЛ"), 1800); state.rebootAtMs = millis() + 1600UL; }
    else if (clicks == 7) { state.weatherOk = false; showOsdPopup(7, "ОБНОВЛЕНИЕ ПОГОДЫ..."); }
    else if (clicks == 8) { cfg.invertDisplay = !cfg.invertDisplay; saveConfig(); showOsdPopup(8, cfg.invertDisplay ? "ИНВЕРСИЯ: ВКЛ" : "ИНВЕРСИЯ: ВЫКЛ"); }
    else if (clicks == 9) { if (state.timerRunning) { stopTimer(); showOsdPopup(9, "ТАЙМЕР: СТОП"); } else { startTimerSec(300); showOsdPopup(9, "ТАЙМЕР: 5 МИН"); } }
    else if (clicks >= 10) { cfg.manualCarousel = !cfg.manualCarousel; saveConfig(); showOsdPopup(10, cfg.manualCarousel ? "РЕЖИМ: Р" : "РЕЖИМ: А"); }
  }
  updateRelays();
  updateStatusLeds();
}

void updateSlowSensorsAndGps() {
  if (cfg.gpsEnabled && isValidGpio(cfg.gpsPwrPin)) {
    while (gpsSerial.available() > 0) {
      if (gps.encode(gpsSerial.read())) {
        if (gps.location.isValid()) { state.gpsHasFix = true; if (cfg.coordSource == 0) { state.curLat = gps.location.lat(); state.curLon = gps.location.lng(); } }
        if (gps.satellites.isValid()) state.gpsSats = gps.satellites.value();
        if (gps.hdop.isValid()) { state.gpsHdop = gps.hdop.hdop(); state.accuracyMeters = state.gpsHdop * 2.5f; }
        if (gps.date.isValid() && gps.time.isValid() && gps.date.year() >= 2024) {
          struct tm t; t.tm_year = gps.date.year() - 1900; t.tm_mon = gps.date.month() - 1;
          t.tm_mday = gps.date.day(); t.tm_hour = gps.time.hour(); t.tm_min = gps.time.minute(); t.tm_sec = gps.time.second();
          state.gpsEpoch = mktime(&t); state.lastGpsSyncMs = millis();
        }
      }
    }
  }
  static unsigned long lastSensMs = 0;
  if (millis() - lastSensMs >= 5000) {
    lastSensMs = millis();
    readLocalWeatherSensors();
    readPowerSensors();
    // Контроль срока актуальности метеоданных внешних узлов (по умолчанию 30 + 1 = 31 мин)
    unsigned long nowM = millis();
    for (auto &n : state.loraNodes) {
      if (n.lastMeteoMs == 0) continue;
      uint32_t perMin = 30;
      if (n.note.endsWith("м") && n.note.toInt() > 0) perMin = max(30L, n.note.toInt());
      unsigned long maxAgeMs = (unsigned long)(perMin + 1) * 60000UL;
      if (nowM - n.lastMeteoMs > maxAgeMs) {
        n.temp = NAN; n.hum = NAN; n.press = NAN;
        n.wind = NAN; n.light = NAN; n.liquid = NAN;
        n.lastMeteoMs = 0;
      }
    }
  }
}

void updateSensorsAndGps() {
  updateUiInputsFast();
  updateSlowSensorsAndGps();
}
#endif
