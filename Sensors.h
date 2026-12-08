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
void readLocalWeatherSensors() {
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
bool isValidGpio(uint8_t p) { return (p > 0 && p != 255); }
void readPowerSensors() {
  if (isValidGpio(cfg.batAdcPin)) {
    if (cfg.batAdcPin == 1) { pinMode(37, OUTPUT); digitalWrite(37, HIGH); delay(2); }
    uint32_t mv = analogReadMilliVolts(cfg.batAdcPin);
    if (cfg.batAdcPin == 1) digitalWrite(37, LOW);
    state.batVolts = (mv / 1000.0f) * cfg.batDivMult;
    if (state.batVolts > 2.5f) {
      state.batPct = constrain((int)lroundf(((state.batVolts - 3.25f) / 0.95f) * 100.0f), 0, 100);
    } else state.batPct = -1;
  } else { state.batVolts = 0.0f; state.batPct = -1; }
  if (isValidGpio(cfg.solarAdcPin)) {
    uint32_t smv = analogReadMilliVolts(cfg.solarAdcPin);
    state.solarVolts = (smv / 1000.0f) * 2.0f;
    float maxV = (cfg.solarMaxV > 1.0f) ? cfg.solarMaxV : 6.0f;
    state.solarPct = constrain((int)lroundf((state.solarVolts / maxV) * 100.0f), 0, 100);
  } else { state.solarVolts = 0.0f; state.solarPct = -1; }
  if (isValidGpio(cfg.usbDetectPin)) state.usbPresent = (digitalRead(cfg.usbDetectPin) == HIGH);
  else if (state.batPct < 0 || Serial) state.usbPresent = true;
  else state.usbPresent = (state.batVolts >= 4.10f);
  state.batCharging = (state.batPct >= 0 && state.batPct < 98 && (state.usbPresent || state.solarVolts >= 4.5f));
}
void setRelayState(int id, bool on) {
  if (id == 1 && isValidGpio(cfg.relay1Pin)) {
    pinMode(cfg.relay1Pin, OUTPUT); digitalWrite(cfg.relay1Pin, on ? HIGH : LOW); state.relay1State = on;
  } else if (id == 2 && isValidGpio(cfg.relay2Pin)) {
    pinMode(cfg.relay2Pin, OUTPUT); digitalWrite(cfg.relay2Pin, on ? HIGH : LOW); state.relay2State = on;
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
void writeSingleLedPwm(uint8_t pin, bool on, bool isErr) {
  if (!isValidGpio(pin)) return;
  analogWrite(pin, on ? getLedPwmLevel(isErr) : 0);
}
void writeRgbColor(uint8_t r, uint8_t g, uint8_t b, bool isErr = false) {
  if (cfg.rgbMode == 0) return;
  uint8_t scale = getLedPwmLevel(isErr);
  r = (uint8_t)((r * scale) / 255); g = (uint8_t)((g * scale) / 255); b = (uint8_t)((b * scale) / 255);
  if (cfg.rgbMode == 3) {
    if (!isValidGpio(cfg.rgbRPin) || !isValidGpio(cfg.rgbGPin)) return;
    if (r > 10 && g > 10) {
      bool ph = ((millis() / 8) % 2 == 0);
      digitalWrite(cfg.rgbRPin, ph ? HIGH : LOW); digitalWrite(cfg.rgbGPin, ph ? LOW : HIGH);
    } else if (r > 10) { digitalWrite(cfg.rgbRPin, HIGH); digitalWrite(cfg.rgbGPin, LOW); }
    else if (g > 10) { digitalWrite(cfg.rgbRPin, LOW); digitalWrite(cfg.rgbGPin, HIGH); }
    else { digitalWrite(cfg.rgbRPin, LOW); digitalWrite(cfg.rgbGPin, LOW); }
    return;
  }
  bool inv = (cfg.rgbMode == 2);
  if (isValidGpio(cfg.rgbRPin)) analogWrite(cfg.rgbRPin, inv ? (255 - r) : r);
  if (isValidGpio(cfg.rgbGPin)) analogWrite(cfg.rgbGPin, inv ? (255 - g) : g);
  if (isValidGpio(cfg.rgbBPin)) analogWrite(cfg.rgbBPin, inv ? (255 - b) : b);
}
void updateStatusLeds() {
  unsigned long now = millis();
  bool fastBlink = ((now / 150UL) % 2 == 0);
  int dt = state.diagLedTarget; bool de = state.diagLedIsErr;
  bool loraErr = (dt == 3 && de);
  writeSingleLedPwm(cfg.ledLoraPin, loraErr ? true : (now < state.ledLoraFlashUntil), loraErr);
  writeSingleLedPwm(cfg.ledTimerPin, state.timerRinging ? fastBlink : state.timerRunning, state.timerRinging);
  writeSingleLedPwm(cfg.ledAlarmPin, state.alarmRinging ? fastBlink : cfg.alarmEnabled, state.alarmRinging);
  bool tmpErr = (dt == 5 && de);
  bool tmpOn = tmpErr ? true : ((now < state.ledTempFlashUntil) ? !state.weatherSlideActive : state.weatherSlideActive);
  writeSingleLedPwm(cfg.ledTempPin, tmpOn, tmpErr);
  bool n24Err = (dt == 0 && de);
  bool n24 = n24Err ? true : ((cfg.radio24Mode == 1) ? (((now % 1500UL) < 90UL) || (((now % 1500UL) >= 200UL) && ((now % 1500UL) < 290UL))) : ((WiFi.status() == WL_CONNECTED) ? true : ((now % 2000UL) < 80UL)));
  writeSingleLedPwm(cfg.ledNet24Pin, n24, n24Err);
  bool gpsErr = (dt == 1 && de);
  writeSingleLedPwm(cfg.ledGpsPin, gpsErr ? true : state.gpsHasFix, gpsErr);
  bool mqErr = (dt == 4 && de);
  writeSingleLedPwm(cfg.ledMqttPin, mqErr ? true : state.mqttConnected, mqErr);
  if (cfg.rgbMode > 0) {
    uint8_t r = 0, g = 0, b = 0;
    bool hasBlue = (cfg.rgbMode != 3 && isValidGpio(cfg.rgbBPin));
    if (de && dt >= 0) { r = 255; g = 0; b = 0; }
    else if ((now < state.ledLoraFlashUntil) && !isValidGpio(cfg.ledLoraPin)) { r = 255; g = 255; b = hasBlue ? 255 : 0; }
    else if (state.gpsHasFix && !isValidGpio(cfg.ledGpsPin) && ((now % 3000UL) < 90UL)) { r = 0; g = 220; b = 0; }
    else if (state.mqttConnected && !isValidGpio(cfg.ledMqttPin)) { r = 0; g = 180; b = hasBlue ? 180 : 0; }
    else if (!isValidGpio(cfg.ledNet24Pin)) {
      if (cfg.radio24Mode == 1) { r = 0; g = hasBlue ? 140 : 120; b = hasBlue ? 240 : 0; }
      else if (WiFi.status() == WL_CONNECTED) { r = hasBlue ? 0 : 110; g = hasBlue ? 40 : 160; b = hasBlue ? 220 : 0; }
      else { r = 90; g = 0; b = 0; }
    }
    writeRgbColor(r, g, b, de);
  }
}
void initSensorsAndGps() {
  if (cfg.btnPin != 255) {
    pinMode(cfg.btnPin, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(cfg.btnPin), onButtonIsr, CHANGE);
  }
  if (cfg.launcherBtnPin > 0 && cfg.launcherBtnPin != 255 && cfg.launcherBtnPin != cfg.btnPin) {
    pinMode(cfg.launcherBtnPin, INPUT_PULLUP);
  }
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
  if (isValidGpio(cfg.sensorSdaPin) && isValidGpio(cfg.sensorSclPin)) {
    sensorWire.begin(cfg.sensorSdaPin, cfg.sensorSclPin);
    bmeReady = initBmeBmp280(); ahtReady = initAhtSensor(); shtReady = initSht31Sensor(); bhReady = initBh1750Sensor();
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
  if (state.menuLevel == 0) return 6;
  if (state.menuLevel == 1) return (state.menuSub == 1) ? 5 : ((state.menuSub == 4) ? 3 : 4);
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
    else if (ix == 5) { state.menuOpen = false; state.rebootRequested = true; }
    else { state.menuLevel = 1; state.menuSub = ix; state.menuIdx = 0; }
  } else if (lv == 1) {
    if (ix == 0) { state.menuLevel = 0; state.menuIdx = sb; }
    else if (sb == 1) {
      if (ix <= 3) { uint8_t m = ix - 1; cfg.radio24Mode = m; state.menuOpen = false; showOsdPopup(6, m == 0 ? "Wi-Fi ВКЛ" : (m == 1 ? "BLE ВКЛ" : "2.4G ВЫКЛ"), 1800); state.rebootAtMs = millis() + 1600UL; }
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

void updateSensorsAndGps() {
  if (state.menuOpen && (millis() - state.menuLastActMs > 20000UL)) state.menuOpen = false;
  if (state.launcherActive && (millis() - state.launcherLastActMs > 30000UL)) state.launcherActive = false;
  static unsigned long lastTouchMs = 0; uint8_t tCell = 0;
  if (millis() - lastTouchMs > 350 && readTouchCell(tCell)) {
    lastTouchMs = millis(); state.launcherLastActMs = millis();
    if (!state.launcherActive) { state.launcherActive = true; state.launcherIdx = tCell; }
    else { state.launcherIdx = tCell; execLauncherIcon(tCell); }
  }
  if (cfg.launcherBtnPin > 0 && cfg.launcherBtnPin != 255 && cfg.launcherBtnPin != cfg.btnPin) {
    static unsigned long lBtnDown = 0; static bool lBtnHeld = false;
    bool pr = (digitalRead(cfg.launcherBtnPin) == LOW);
    if (pr && lBtnDown == 0) { lBtnDown = millis(); lBtnHeld = false; }
    else if (pr && !lBtnHeld && (millis() - lBtnDown >= 1800)) { lBtnHeld = true; if (state.launcherActive) execLauncherIcon(state.launcherIdx); else { state.launcherActive = true; state.launcherLastActMs = millis(); } }
    else if (!pr && lBtnDown > 0) {
      if (!lBtnHeld && (millis() - lBtnDown > 35)) {
        state.launcherLastActMs = millis();
        if (!state.launcherActive) state.launcherActive = true;
        else state.launcherIdx = (state.launcherIdx + 1) % 9;
      }
      lBtnDown = 0;
    }
  }
  if (irqDownMs > 0 && (millis() - irqDownMs >= 1800)) {
    irqDownMs = 0; irqClickCount = 0; state.menuLastActMs = millis();
    if (state.launcherActive) execLauncherIcon(state.launcherIdx);
    else if (!state.menuOpen) { state.menuOpen = true; state.menuLevel = 0; state.menuSub = 0; state.menuIdx = 0; }
    else execMenuAction();
  }
  if (irqClickCount > 0 && (millis() - irqLastUpMs > 450)) {
    uint8_t clicks = irqClickCount; irqClickCount = 0; state.menuLastActMs = millis();
    if (state.alarmRinging || state.timerRinging) { state.alarmRinging = false; stopTimer(); }
    else if (state.launcherActive) { state.launcherLastActMs = millis(); state.launcherIdx = (state.launcherIdx + 1) % 9; }
    else if (state.menuOpen) { state.menuIdx = (state.menuIdx + 1) % getMenuCount(); }
    else if (clicks == 1) { state.nextSlideRequested = true; }
    else if (clicks == 2) { if (state.chatSlideActive) { state.unreadMeshMsg = false; showOsdPopup(2, "ПРОЧИТАНО"); } else { triggerNodeScan(); showOsdPopup(2, "ПОИСК НОД..."); } }
    else if (clicks == 3) { uint8_t b = (cfg.internalOledBrightness < 64) ? 64 : ((cfg.internalOledBrightness < 128) ? 128 : ((cfg.internalOledBrightness < 200) ? 200 : 255)); if (cfg.internalOledBrightness >= 250) b = 30; cfg.internalOledBrightness = b; cfg.extDispBrightness = b; state.brightnessDirty = true; saveConfig(); showOsdPopup(3, "ЯРКОСТЬ: " + String((b * 100) / 255) + "%"); }
    else if (clicks == 4) { cfg.alarmEnabled = !cfg.alarmEnabled; saveConfig(); showOsdPopup(4, cfg.alarmEnabled ? "БУДИЛЬНИК: ВКЛ" : "БУДИЛЬНИК: ВЫКЛ"); }
    else if (clicks == 5) { showOsdPopup(5, "1:Сл 2:Скан 3:Ярк 4:Буд 6:2.4G 7:Пог 8:Инв 9:Тмр 10:А/Р", 5500); }
    else if (clicks == 6) { cfg.radio24Mode = (cfg.radio24Mode + 1) % 3; showOsdPopup(6, cfg.radio24Mode == 0 ? "Wi-Fi ВКЛ" : (cfg.radio24Mode == 1 ? "BLE ВКЛ" : "2.4G ВЫКЛ"), 1800); state.rebootAtMs = millis() + 1600UL; }
    else if (clicks == 7) { state.weatherOk = false; showOsdPopup(7, "ОБНОВЛЕНИЕ ПОГОДЫ..."); }
    else if (clicks == 8) { cfg.invertDisplay = !cfg.invertDisplay; saveConfig(); showOsdPopup(8, cfg.invertDisplay ? "ИНВЕРСИЯ: ВКЛ" : "ИНВЕРСИЯ: ВЫКЛ"); }
    else if (clicks == 9) { if (state.timerRunning) { stopTimer(); showOsdPopup(9, "ТАЙМЕР: СТОП"); } else { startTimerSec(300); showOsdPopup(9, "ТАЙМЕР: 5 МИН"); } }
    else if (clicks >= 10) { cfg.manualCarousel = !cfg.manualCarousel; saveConfig(); showOsdPopup(10, cfg.manualCarousel ? "РЕЖИМ: Р" : "РЕЖИМ: А"); }
  }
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
  if (millis() - lastSensMs >= 5000) { lastSensMs = millis(); readLocalWeatherSensors(); readPowerSensors(); }
  updateStatusLeds();
}
#endif
