#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>
#include <Wire.h>
#include <TinyGPSPlus.h>
#include "Config.h"

#define IDX_0 0
#define IDX_2 2

TwoWire sensorWire = TwoWire(1);
TinyGPSPlus gps;
HardwareSerial gpsSerial(1);

static int32_t bmeDigT1 = 0, bmeDigT2 = 0, bmeDigT3 = 0;
static int32_t bmeDigP1 = 0, bmeDigP2 = 0, bmeDigP3 = 0, bmeDigP4 = 0, bmeDigP5 = 0;
static int32_t bmeDigP6 = 0, bmeDigP7 = 0, bmeDigP8 = 0, bmeDigP9 = 0;
static int32_t bmeDigH1 = 0, bmeDigH2 = 0, bmeDigH3 = 0, bmeDigH4 = 0, bmeDigH5 = 0, bmeDigH6 = 0;
static uint8_t bmeAddr = 0x76;
static bool bmeReady = false;
static bool ahtReady = false;

static volatile uint8_t irqClickCount = 0;
static volatile bool irqLongPressed = false;
static volatile unsigned long irqDownMs = 0;
static volatile unsigned long irqLastUpMs = 0;

void triggerNodeScan();
void triggerJarvisWake();

void IRAM_ATTR onButtonIsr() {
  bool pressed = (digitalRead(cfg.btnPin) == LOW);
  unsigned long now = millis();
  if (pressed) {
    if (now - irqDownMs > 35) irqDownMs = now;
  } else {
    if (irqDownMs > 0 && (now - irqDownMs > 35)) {
      if (now - irqDownMs >= 800) {
        irqLongPressed = true;
        irqClickCount = 0;
      } else {
        irqClickCount++;
        irqLastUpMs = now;
      }
      irqDownMs = 0;
    }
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
  if (cfg.sensorHumModel == 0) return false;
  sensorWire.beginTransmission(0x38);
  if (sensorWire.endTransmission() != 0) return false;
  sensorWire.beginTransmission(0x38);
  sensorWire.write(cfg.sensorHumModel == 2 ? 0xBE : 0xE1);
  sensorWire.write(0x08); sensorWire.write(0x00);
  sensorWire.endTransmission();
  delay(20);
  return true;
}

void readLocalWeatherSensors() {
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
  }
  float rawT = !isnan(tAht) ? tAht : tBaro;
  state.homeTemp = isnan(rawT) ? NAN : (rawT + cfg.tempOffset);
  state.homeHum = !isnan(hAht) ? hAht : hBaro;
  state.homePress = pMm;
}

void setRelayState(int id, bool on) {
  if (id == 1 && cfg.relay1Pin > 0 && cfg.relay1Pin != 255) {
    pinMode(cfg.relay1Pin, OUTPUT); digitalWrite(cfg.relay1Pin, on ? HIGH : LOW); state.relay1State = on;
  } else if (id == 2 && cfg.relay2Pin > 0 && cfg.relay2Pin != 255) {
    pinMode(cfg.relay2Pin, OUTPUT); digitalWrite(cfg.relay2Pin, on ? HIGH : LOW); state.relay2State = on;
  }
}

void startTimerSec(uint32_t sec) { state.timerRemainingSec = sec; state.timerRunning = (sec > 0); state.timerRinging = false; }
void stopTimer() { state.timerRunning = false; state.timerRemainingSec = 0; state.timerRinging = false; }

void initSensorsAndGps() {
  if (cfg.btnPin != 255) {
    pinMode(cfg.btnPin, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(cfg.btnPin), onButtonIsr, CHANGE);
  }
  if (cfg.buzzerPin > 0 && cfg.buzzerPin != 255) { pinMode(cfg.buzzerPin, OUTPUT); digitalWrite(cfg.buzzerPin, LOW); }
  sensorWire.begin(cfg.sensorSdaPin, cfg.sensorSclPin);
  bmeReady = initBmeBmp280();
  ahtReady = initAhtSensor();
  readLocalWeatherSensors();

  if (cfg.gpsEnabled && cfg.gpsPwrPin > 0 && cfg.gpsPwrPin != 255) {
    pinMode(cfg.gpsPwrPin, OUTPUT); digitalWrite(cfg.gpsPwrPin, LOW);
    gpsSerial.begin(cfg.gpsBaud, SERIAL_8N1, cfg.gpsRxPin, cfg.gpsTxPin);
  }
  if (cfg.coordSource == 2) { state.curLat = cfg.fixedLat; state.curLon = cfg.fixedLon; state.curAlt = cfg.fixedAlt; }
}

void updateSensorsAndGps() {
  if (irqLongPressed) { irqLongPressed = false; triggerJarvisWake(); }
  if (irqClickCount > 0 && (millis() - irqLastUpMs > 420)) {
    uint8_t clicks = irqClickCount; irqClickCount = 0;
    if (state.alarmRinging || state.timerRinging) { state.alarmRinging = false; stopTimer(); }
    else if (clicks == 1) state.nextSlideRequested = true;
    else if (clicks == 2) triggerNodeScan();
    else if (clicks >= 3) setRelayState(1, !state.relay1State);
  }
  if (cfg.gpsEnabled && cfg.gpsPwrPin > 0 && cfg.gpsPwrPin != 255) {
    while (gpsSerial.available() > 0) {
      if (gps.encode(gpsSerial.read())) {
        if (gps.location.isValid()) {
          state.gpsHasFix = true;
          if (cfg.coordSource == 0) { state.curLat = gps.location.lat(); state.curLon = gps.location.lng(); }
        }
        if (gps.satellites.isValid()) state.gpsSats = gps.satellites.value();
        if (gps.hdop.isValid()) { state.gpsHdop = gps.hdop.hdop(); state.accuracyMeters = state.gpsHdop * 2.5f; }
        if (gps.date.isValid() && gps.time.isValid() && gps.date.year() >= 2024) {
          struct tm t;
          t.tm_year = gps.date.year() - 1900; t.tm_mon = gps.date.month() - 1;
          t.tm_mday = gps.date.day(); t.tm_hour = gps.time.hour();
          t.tm_min = gps.time.minute(); t.tm_sec = gps.time.second();
          state.gpsEpoch = mktime(&t); state.lastGpsSyncMs = millis();
        }
      }
    }
  }
  static unsigned long lastSensMs = 0;
  if (millis() - lastSensMs >= 5000) { lastSensMs = millis(); readLocalWeatherSensors(); }
}

#endif
