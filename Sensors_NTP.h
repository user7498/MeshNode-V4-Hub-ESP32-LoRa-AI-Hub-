#ifndef SENSORS_NTP_H
#define SENSORS_NTP_H

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <TinyGPSPlus.h>
#include "Config.h"

#define SZ_48   48
#define IDX_0   0
#define IDX_1   1
#define IDX_2   2
#define IDX_3   3
#define IDX_4   4
#define IDX_6   6
#define IDX_7   7
#define IDX_12  12
#define IDX_13  13
#define IDX_14  14
#define IDX_15  15
#define IDX_40  40

TwoWire sensorWire = TwoWire(1);
TinyGPSPlus gps;
HardwareSerial gpsSerial(1);
WiFiUDP ntpClientUdp;
WiFiUDP ntpServerUdp;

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
  float tBaro = NAN, hBaro = NAN, pMm = NAN;
  float tAht = NAN, hAht = NAN;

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
        float pa = ((p + p1 + p2) >> 8) + ((int64_t)bmeDigP7 << 4);
        pMm = (pa / 256.0f) * 0.00750062f;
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
      if ((st & 0x80) == 0) {
        hAht = (rawH * 100.0f) / 1048576.0f;
        tAht = ((rawT * 200.0f) / 1048576.0f) - 50.0f;
      }
    }
  }

  float rawT = !isnan(tAht) ? tAht : tBaro;
  state.homeTemp  = isnan(rawT) ? NAN : (rawT + cfg.tempOffset);
  state.homeHum   = !isnan(hAht) ? hAht : hBaro;
  state.homePress = pMm;
}
void setRelayState(int id, bool on) {
  if (id == 1 && cfg.relay1Pin > 0 && cfg.relay1Pin != 255) {
    pinMode(cfg.relay1Pin, OUTPUT);
    digitalWrite(cfg.relay1Pin, on ? HIGH : LOW);
    state.relay1State = on;
  } else if (id == 2 && cfg.relay2Pin > 0 && cfg.relay2Pin != 255) {
    pinMode(cfg.relay2Pin, OUTPUT);
    digitalWrite(cfg.relay2Pin, on ? HIGH : LOW);
    state.relay2State = on;
  }
}

void startTimerSec(uint32_t sec) {
  state.timerRemainingSec = sec;
  state.timerRunning = (sec > 0);
  state.timerRinging = false;
}

void stopTimer() {
  state.timerRunning = false;
  state.timerRemainingSec = 0;
  state.timerRinging = false;
}

time_t getCurrentGpsEpoch() {
  if (state.gpsEpoch == 0) return 0;
  return state.gpsEpoch + (millis() - state.lastGpsSyncMs) / 1000;
}

time_t getCurrentNetEpoch() {
  if (state.netEpoch == 0) return 0;
  return state.netEpoch + (millis() - state.lastNetSyncMs) / 1000;
}

time_t getActiveLocalTime() {
  time_t utc = (getCurrentGpsEpoch() > 0) ? getCurrentGpsEpoch() : getCurrentNetEpoch();
  return (utc > 0) ? (utc + cfg.gmtOffsetSec) : 0;
}

String formatTimeHMS(time_t t) {
  if (t <= 0) return "--:--:--";
  struct tm ti; gmtime_r(&t, &ti);
  char b[IDX_12]; snprintf(b, sizeof(b), "%02d:%02d:%02d", ti.tm_hour, ti.tm_min, ti.tm_sec);
  return String(b);
}

String formatTimeHM(time_t t) {
  if (t <= 0) return "--:--";
  struct tm ti; gmtime_r(&t, &ti);
  char b[IDX_12]; snprintf(b, sizeof(b), "%02d:%02d", ti.tm_hour, ti.tm_min);
  return String(b);
}

String formatDateDMY(time_t t) {
  if (t <= 0) return "--.--.----";
  struct tm ti; gmtime_r(&t, &ti);
  char b[IDX_15]; snprintf(b, sizeof(b), "%02d.%02d.%04d", ti.tm_mday, ti.tm_mon + 1, ti.tm_year + 1900);
  return String(b);
}

void syncInternetNtp() {
  if (WiFi.status() != WL_CONNECTED || strlen(cfg.ntpPool) == 0) return;
  uint8_t pkt[SZ_48];
  memset(pkt, 0, SZ_48);
  pkt[IDX_0] = 0x1B;
  ntpClientUdp.beginPacket(cfg.ntpPool, 123);
  ntpClientUdp.write(pkt, SZ_48);
  ntpClientUdp.endPacket();

  unsigned long t0 = millis();
  while (millis() - t0 < 800) {
    if (ntpClientUdp.parsePacket() >= SZ_48) {
      ntpClientUdp.read(pkt, SZ_48);
      uint32_t sec1900 = ((uint32_t)pkt[IDX_40] << 24) | ((uint32_t)pkt[IDX_40 + 1] << 16) |
                         ((uint32_t)pkt[IDX_40 + 2] << 8) | (uint32_t)pkt[IDX_40 + 3];
      if (sec1900 > 2208988800UL) {
        state.netEpoch = sec1900 - 2208988800UL;
        state.lastNetSyncMs = millis();
        state.netTimeSynced = true;
      }
      break;
    }
  }
}

void handleLocalNtpServer() {
  if (!cfg.ntpServerEnabled) return;
  int sz = ntpServerUdp.parsePacket();
  if (sz < SZ_48) return;
  uint8_t req[SZ_48];
  ntpServerUdp.read(req, SZ_48);

  time_t nowUtc = (getCurrentGpsEpoch() > 0) ? getCurrentGpsEpoch() : getCurrentNetEpoch();
  if (nowUtc <= 0) return;
  uint32_t ntpSec = (uint32_t)nowUtc + 2208988800UL;

  uint8_t resp[SZ_48];
  memset(resp, 0, SZ_48);
  resp[IDX_0] = 0x24;
  resp[IDX_1] = (getCurrentGpsEpoch() > 0) ? 1 : 2;
  resp[IDX_2] = req[IDX_2];
  resp[IDX_3] = 0xEC;
  resp[IDX_12] = 'G'; resp[IDX_13] = 'P'; resp[IDX_14] = 'S'; resp[IDX_15] = 0;

  for (int i = 0; i < 4; i++) {
    uint8_t b = (ntpSec >> (24 - i * 8)) & 0xFF;
    resp[16 + i] = b; resp[32 + i] = b; resp[40 + i] = b;
  }
  ntpServerUdp.beginPacket(ntpServerUdp.remoteIP(), ntpServerUdp.remotePort());
  ntpServerUdp.write(resp, SZ_48);
  ntpServerUdp.endPacket();
}

void initSensorsAndGps() {
  if (cfg.btnPin != 255) {
    pinMode(cfg.btnPin, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(cfg.btnPin), onButtonIsr, CHANGE);
  }
  if (cfg.buzzerPin > 0 && cfg.buzzerPin != 255) {
    pinMode(cfg.buzzerPin, OUTPUT);
    digitalWrite(cfg.buzzerPin, LOW);
  }

  sensorWire.begin(cfg.sensorSdaPin, cfg.sensorSclPin);
  bmeReady = initBmeBmp280();
  ahtReady = initAhtSensor();
  readLocalWeatherSensors();

  if (cfg.gpsEnabled && cfg.gpsPwrPin > 0 && cfg.gpsPwrPin != 255) {
    pinMode(cfg.gpsPwrPin, OUTPUT);
    digitalWrite(cfg.gpsPwrPin, LOW);
    gpsSerial.begin(cfg.gpsBaud, SERIAL_8N1, cfg.gpsRxPin, cfg.gpsTxPin);
  }

  if (cfg.coordSource == 2) {
    state.curLat = cfg.fixedLat;
    state.curLon = cfg.fixedLon;
    state.curAlt = cfg.fixedAlt;
  }

  ntpClientUdp.begin(2390);
  if (cfg.ntpServerEnabled) ntpServerUdp.begin(123);
}

void triggerNodeScan();
void triggerJarvisWake();

void updateSensorsAndGps() {
  if (irqLongPressed) {
    irqLongPressed = false;
    triggerJarvisWake();
  }
  if (irqClickCount > 0 && (millis() - irqLastUpMs > 420)) {
    uint8_t clicks = irqClickCount;
    irqClickCount = 0;
    if (state.alarmRinging || state.timerRinging) {
      state.alarmRinging = false;
      stopTimer();
    } else if (clicks == 1) {
      state.nextSlideRequested = true;
    } else if (clicks == 2) {
      triggerNodeScan();
    } else if (clicks >= 3) {
      setRelayState(1, !state.relay1State);
    }
  }

  if (cfg.gpsEnabled && cfg.gpsPwrPin > 0 && cfg.gpsPwrPin != 255) {
    while (gpsSerial.available() > 0) {
      if (gps.encode(gpsSerial.read())) {
        if (gps.location.isValid()) {
          state.gpsHasFix = true;
          if (cfg.coordSource == 0) {
            state.curLat = gps.location.lat();
            state.curLon = gps.location.lng();
          }
        }
        if (gps.satellites.isValid()) state.gpsSats = gps.satellites.value();
        if (gps.hdop.isValid()) {
          state.gpsHdop = gps.hdop.hdop();
          state.accuracyMeters = state.gpsHdop * 2.5f;
        }
        if (gps.date.isValid() && gps.time.isValid() && gps.date.year() >= 2024) {
          struct tm t;
          t.tm_year = gps.date.year() - 1900; t.tm_mon = gps.date.month() - 1;
          t.tm_mday = gps.date.day(); t.tm_hour = gps.time.hour();
          t.tm_min = gps.time.minute(); t.tm_sec = gps.time.second();
          state.gpsEpoch = mktime(&t);
          state.lastGpsSyncMs = millis();
        }
      }
    }
  }

  static unsigned long lastSensMs = 0;
  if (millis() - lastSensMs >= 5000) {
    lastSensMs = millis();
    readLocalWeatherSensors();
  }
}

void updateNtpAndClock() {
  handleLocalNtpServer();

  static unsigned long lastNtpSyncMs = 0;
  if (WiFi.status() == WL_CONNECTED && (!state.netTimeSynced || (millis() - lastNtpSyncMs >= 1800000UL))) {
    lastNtpSyncMs = millis();
    syncInternetNtp();
  }

  static unsigned long lastSecTickMs = 0;
  if (millis() - lastSecTickMs >= 1000) {
    lastSecTickMs = millis();
    const char* eyes[IDX_7] = { "^ ^", "v v", "^ v", "v ^", "o o", "- -", "> <" };
    state.ntpEyeStr = String(eyes[random(0, 7)]);

    if (state.voiceListening && millis() > state.voiceActiveUntil) {
      state.voiceListening = false;
      state.facePhraseRuntime = "";
    }

    if (state.timerRunning && state.timerRemainingSec > 0) {
      state.timerRemainingSec--;
      if (state.timerRemainingSec == 0) {
        state.timerRunning = false;
        state.timerRinging = true;
      }
    }

    time_t loc = getActiveLocalTime();
    if (cfg.alarmEnabled && loc > 0) {
      struct tm ti; gmtime_r(&loc, &ti);
      if (ti.tm_hour == cfg.alarmHour && ti.tm_min == cfg.alarmMin && state.lastAlarmTriggerMin != ti.tm_min) {
        state.lastAlarmTriggerMin = ti.tm_min;
        state.alarmRinging = true;
        state.facePhraseRuntime = String(cfg.alarmText);
      }
    }

    if (cfg.buzzerPin > 0 && cfg.buzzerPin != 255) {
      static bool buzToggle = false;
      if (state.alarmRinging || state.timerRinging) {
        buzToggle = !buzToggle;
        digitalWrite(cfg.buzzerPin, buzToggle ? HIGH : LOW);
      } else {
        digitalWrite(cfg.buzzerPin, LOW);
      }
    }
  }
}

#endif
