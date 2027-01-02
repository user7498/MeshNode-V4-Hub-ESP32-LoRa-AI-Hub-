#ifndef NTP_CLOCK_H
#define NTP_CLOCK_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <Wire.h>
#include "Config.h"
#include "Sensors.h"

static bool ds3231Checked = false;
static bool ds3231Present = false;
static unsigned long lastDs3231SyncMs = 0;

uint8_t dsBcd2Dec(uint8_t v) { return ((v >> 4) * 10) + (v & 0x0F); }
uint8_t dsDec2Bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

void writeDs3231Utc(time_t utcEp) {
  if (!ds3231Present || utcEp < 1700000000L) return;
  if (lastDs3231SyncMs > 0 && (millis() - lastDs3231SyncMs < 3600000UL)) return;
  struct tm ti; gmtime_r(&utcEp, &ti);
  Wire.beginTransmission(0x68);
  Wire.write(0x00);
  Wire.write(dsDec2Bcd(ti.tm_sec));
  Wire.write(dsDec2Bcd(ti.tm_min));
  Wire.write(dsDec2Bcd(ti.tm_hour));
  Wire.write(dsDec2Bcd(ti.tm_wday + 1));
  Wire.write(dsDec2Bcd(ti.tm_mday));
  Wire.write(dsDec2Bcd(ti.tm_mon + 1));
  Wire.write(dsDec2Bcd((ti.tm_year >= 100) ? (ti.tm_year - 100) : 26));
  if (Wire.endTransmission() == 0) lastDs3231SyncMs = millis();
}

time_t readDs3231Utc() {
  if (!ds3231Checked) {
    ds3231Checked = true;
    Wire.beginTransmission(0x68);
    ds3231Present = (Wire.endTransmission() == 0);
    state.ds3231Present = ds3231Present;
  } else if (state.ds3231Present) {
    ds3231Present = true;
  }
  if (!ds3231Present) return 0;
  Wire.beginTransmission(0x68);
  Wire.write(0x00);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom((uint8_t)0x68, (uint8_t)7) < 7) return 0;
  struct tm ti = {0};
  ti.tm_sec  = dsBcd2Dec(Wire.read() & 0x7F);
  ti.tm_min  = dsBcd2Dec(Wire.read() & 0x7F);
  ti.tm_hour = dsBcd2Dec(Wire.read() & 0x3F);
  Wire.read();
  ti.tm_mday = dsBcd2Dec(Wire.read() & 0x3F);
  ti.tm_mon  = dsBcd2Dec(Wire.read() & 0x1F) - 1;
  ti.tm_year = dsBcd2Dec(Wire.read()) + 100;
  time_t ep = mktime(&ti);
  return (ep > 1700000000L) ? ep : 0;
}

#define SZ_48   48
#define IDX_1   1
#define IDX_2   2
#define IDX_3   3
#define IDX_7   7
#define IDX_12  12
#define IDX_13  13
#define IDX_14  14
#define IDX_15  15
#define IDX_40  40

WiFiUDP ntpClientUdp;
WiFiUDP ntpServerUdp;

time_t getCurrentGpsEpoch() {
  if (state.gpsEpoch == 0) return 0;
  return state.gpsEpoch + (millis() - state.lastGpsSyncMs) / 1000;
}

time_t getCurrentNetEpoch() {
  if (state.netEpoch == 0) return 0;
  return state.netEpoch + (millis() - state.lastNetSyncMs) / 1000;
}

time_t getCurrentLoraEpoch() {
  if (state.loraEpoch == 0) return 0;
  return state.loraEpoch + (millis() - state.lastLoraSyncMs) / 1000;
}

time_t getCurrentRtcEpoch() {
  if (!state.ds3231Present) return 0;
  if (state.rtcEpoch == 0 || (millis() - state.lastRtcSyncMs > 60000UL)) {
    time_t r = readDs3231Utc();
    if (r > 1700000000L) { state.rtcEpoch = r; state.lastRtcSyncMs = millis(); }
  }
  if (state.rtcEpoch == 0) return 0;
  return state.rtcEpoch + (millis() - state.lastRtcSyncMs) / 1000;
}

time_t getActiveLocalTime() {
  time_t utc = (getCurrentGpsEpoch() > 0) ? getCurrentGpsEpoch() : ((getCurrentNetEpoch() > 0) ? getCurrentNetEpoch() : getCurrentLoraEpoch());
  if (utc > 1700000000L && (state.gpsEpoch > 0 || state.netEpoch > 0)) {
    writeDs3231Utc(utc);
  }
  if (utc == 0) {
    time_t rtcUtc = getCurrentRtcEpoch();
    if (rtcUtc > 1700000000L) {
      utc = rtcUtc;
      state.netEpoch = rtcUtc;
      state.lastNetSyncMs = millis();
    }
  }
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

inline String getNowTimeHM() {
  return formatTimeHM(getActiveLocalTime());
}

String formatDateDMY(time_t t) {
  if (t <= 0) return "--.--.----";
  struct tm ti; gmtime_r(&t, &ti);
  char b[IDX_15]; snprintf(b, sizeof(b), "%02d.%02d.%04d", ti.tm_mday, ti.tm_mon + 1, ti.tm_year + 1900);
  return String(b);
}
void saveEpochToNvs(time_t ep) {
  if (ep <= 1700000000L) return;
  static time_t lastSavedEp = 0;
  if (abs((long)(ep - lastSavedEp)) < 600L) return;
  lastSavedEp = ep;
  prefs.begin("mesh_ai_hub", false);
  prefs.putULong("last_ep", (uint32_t)ep);
  prefs.end();
}

void restoreEpochFromNvs() {
  if (state.netEpoch > 0 || state.gpsEpoch > 0 || state.loraEpoch > 0) return;
  prefs.begin("mesh_ai_hub", true);
  uint32_t savedEp = prefs.getULong("last_ep", 0);
  prefs.end();
  if (savedEp > 1700000000UL) {
    state.loraEpoch = (time_t)savedEp;
    state.lastLoraSyncMs = millis();
  }
}

bool checkRealInternet() {
  if (WiFi.status() != WL_CONNECTED) { state.hasInternet = false; return false; }
  static unsigned long lastChkMs = 0;
  if (lastChkMs > 0 && millis() - lastChkMs < 30000UL) return state.hasInternet;
  lastChkMs = millis();
  WiFiClient probe;
  if (cfg.proxyType > 0 && strlen(cfg.proxyHost) > 0 && cfg.proxyPort > 0) {
    state.hasInternet = probe.connect(cfg.proxyHost, cfg.proxyPort, 250);
  } else {
    IPAddress testIp(77, 88, 8, 8);
    state.hasInternet = probe.connect(testIp, 53, 250);
  }
  probe.stop();
  return state.hasInternet;
}

void syncInternetNtp() {
  restoreEpochFromNvs();
  if (WiFi.status() != WL_CONNECTED || strlen(cfg.ntpPool) == 0 || !checkRealInternet()) {
    if (state.lastNtpOkMs == 0 || millis() - state.lastNtpOkMs > 7200000UL) state.netTimeSynced = false;
    return;
  }
  String pool = String(cfg.ntpPool);
  int p = 0;
  while (p < (int)pool.length()) {
    int c = pool.indexOf(',', p);
    String host = (c >= 0) ? pool.substring(p, c) : pool.substring(p);
    host.trim();
    if (host.length() > 2) {
      uint8_t pkt[SZ_48]; memset(pkt, 0, SZ_48); pkt[IDX_0] = 0x1B;
      if (ntpClientUdp.beginPacket(host.c_str(), 123) == 1) {
        ntpClientUdp.write(pkt, SZ_48); ntpClientUdp.endPacket();
        unsigned long t0 = millis();
        while (millis() - t0 < 400) {
          if (ntpClientUdp.parsePacket() >= SZ_48) {
            ntpClientUdp.read(pkt, SZ_48);
            uint32_t sec1900 = ((uint32_t)pkt[IDX_40] << 24) | ((uint32_t)pkt[IDX_40 + 1] << 16) |
                               ((uint32_t)pkt[IDX_40 + 2] << 8) | (uint32_t)pkt[IDX_40 + 3];
            if (sec1900 > 2208988800UL) {
              state.netEpoch = sec1900 - 2208988800UL;
              state.lastNetSyncMs = millis();
              state.lastNtpOkMs = millis();
              state.netTimeSynced = true;
              saveEpochToNvs(state.netEpoch);
              return;
            }
          }
        }
      }
    }
    if (c < 0) break; else p = c + 1;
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

void applySystemTimezone() {
  int totalMin = cfg.gmtOffsetSec / 60;
  int hh = -(totalMin / 60);
  int mm = abs(totalMin % 60);
  char tzBuf[24];
  if (mm == 0) snprintf(tzBuf, sizeof(tzBuf), "UTC%+d", hh);
  else snprintf(tzBuf, sizeof(tzBuf), "UTC%+d:%02d", hh, mm);
  setenv("TZ", tzBuf, 1);
  tzset();
}

void initNtpService() {
  applySystemTimezone();
  ntpClientUdp.begin(2390);
  if (cfg.ntpServerEnabled) ntpServerUdp.begin(123);
}

void updateNtpAndClock() {
  restoreEpochFromNvs();
  handleLocalNtpServer();

  static unsigned long lastNtpSyncMs = 0;
  const unsigned long ntpPeriodMs = 1800000UL;
  if (WiFi.status() == WL_CONNECTED && (!state.netTimeSynced || (millis() - lastNtpSyncMs >= ntpPeriodMs))) {
    lastNtpSyncMs = millis();
    syncInternetNtp();
  }
  time_t curUtc = (getCurrentGpsEpoch() > 0) ? getCurrentGpsEpoch() : ((getCurrentNetEpoch() > 0) ? getCurrentNetEpoch() : getCurrentLoraEpoch());
  if (curUtc > 1700000000L) saveEpochToNvs(curUtc);

  unsigned long elapsedNtp = millis() - lastNtpSyncMs;
  state.ntpCountdownSec = (elapsedNtp < ntpPeriodMs) ? ((ntpPeriodMs - elapsedNtp) / 1000UL) : 0;


  static unsigned long lastSecTickMs = 0;
  if (millis() - lastSecTickMs >= 1000) {
    lastSecTickMs = millis();
    const char* eyes[IDX_7] = { "^ ^", "v v", "^ v", "v ^", "o o", "- -", "> <" };
    state.ntpEyeStr = String(eyes[random(0, 7)]);

    if (state.voiceListening && millis() > state.voiceActiveUntil) {
      state.voiceListening = false;
      state.facePhraseRuntime = "";
    }
    bool cur24Conn = (cfg.radio24Mode == 1) ? state.bleClientConnected : ((WiFi.getMode() & WIFI_AP) && WiFi.status() != WL_CONNECTED ? true : (WiFi.status() == WL_CONNECTED));
    if (cur24Conn && !state.prevNet24Connected) state.net24ConnStartMs = millis();
    else if (!cur24Conn) state.net24ConnStartMs = 0;
    state.prevNet24Connected = cur24Conn;
    bool curExtPwr = (state.usbPresent || state.batCharging || state.solarPct > 10);
    if (curExtPwr) {
      if (!state.prevExtPwrPresent || state.batChgStartMs == 0) { state.batChgStartMs = millis(); state.batFullReachedMs = 0; }
      if (state.batPct >= 100 && state.batFullReachedMs == 0) state.batFullReachedMs = millis();
      else if (state.batPct >= 0 && state.batPct < 98) state.batFullReachedMs = 0;
      state.batDischStartMs = 0; state.batDischStartPct = -1;
    } else {
      if (state.prevExtPwrPresent || state.batDischStartMs == 0) { state.batDischStartMs = millis(); state.batDischStartPct = state.batPct; }
      state.batChgStartMs = 0; state.batFullReachedMs = 0;
    }
    state.prevExtPwrPresent = curExtPwr;
    uint32_t curPktSum = state.loraRxCount + state.loraTxCount;
    static uint32_t winPkts[60] = {0}; static uint8_t winIdx = 0;
    uint32_t dPkt = (curPktSum >= state.prevLoraPktSum) ? (curPktSum - state.prevLoraPktSum) : 0;
    state.prevLoraPktSum = curPktSum; winPkts[winIdx] = dPkt; winIdx = (winIdx + 1) % 60;
    uint32_t sum60 = 0; for (int k = 0; k < 60; k++) sum60 += winPkts[k];
    float toaMs = 250.0f * (float)(1 << constrain((int)cfg.loraSf - 9, 0, 4)) * (250.0f / max(62.5f, cfg.loraBw));
    state.loraAirUtilPct = (uint8_t)constrain((int)((sum60 * toaMs) / 600.0f), 0, 100);

        if (state.timerRunning) {
      if (state.timerEndMs == 0 && state.timerRemainingSec > 0) state.timerEndMs = millis() + (unsigned long)state.timerRemainingSec * 1000UL;
      long remMs = (long)(state.timerEndMs - millis());
      if (remMs <= 0) {
        state.timerRemainingSec = 0; state.timerEndMs = 0;
        state.timerRunning = false; state.timerRinging = true;
      } else {
        state.timerRemainingSec = (uint32_t)((remMs + 999L) / 1000L);
      }
    } else state.timerEndMs = 0;

    time_t loc = getActiveLocalTime();
    if (cfg.alarmEnabled && loc > 0) {
      struct tm ti; gmtime_r(&loc, &ti);
      uint8_t monBit = (ti.tm_wday == 0) ? 6 : (ti.tm_wday - 1);
      bool dayOk = (cfg.alarmDaysMask & (1 << monBit)) != 0;
      if (dayOk && ti.tm_hour == cfg.alarmHour && ti.tm_min == cfg.alarmMin && state.lastAlarmTriggerMin != ti.tm_min) {
        state.lastAlarmTriggerMin = ti.tm_min;
        state.alarmRinging = true;
        state.facePhraseRuntime = String(cfg.alarmText);
      }
    }
    if (cfg.buzzerPin > 0 && cfg.buzzerPin != 255) {
      static bool buzToggle = false;
      if (state.alarmRinging || state.timerRinging) { buzToggle = !buzToggle; digitalWrite(cfg.buzzerPin, buzToggle ? HIGH : LOW); }
      else digitalWrite(cfg.buzzerPin, LOW);
    }
  }
}

#endif
