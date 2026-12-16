#ifndef NTP_CLOCK_H
#define NTP_CLOCK_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include "Config.h"
#include "Sensors.h"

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

time_t getActiveLocalTime() {
  time_t utc = (getCurrentGpsEpoch() > 0) ? getCurrentGpsEpoch() : ((getCurrentNetEpoch() > 0) ? getCurrentNetEpoch() : getCurrentLoraEpoch());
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
void syncInternetNtp() {
  if (WiFi.status() != WL_CONNECTED || strlen(cfg.ntpPool) == 0) return;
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
        while (millis() - t0 < 700) {
          if (ntpClientUdp.parsePacket() >= SZ_48) {
            ntpClientUdp.read(pkt, SZ_48);
            uint32_t sec1900 = ((uint32_t)pkt[IDX_40] << 24) | ((uint32_t)pkt[IDX_40 + 1] << 16) |
                               ((uint32_t)pkt[IDX_40 + 2] << 8) | (uint32_t)pkt[IDX_40 + 3];
            if (sec1900 > 2208988800UL) {
              state.netEpoch = sec1900 - 2208988800UL;
              state.lastNetSyncMs = millis();
              state.netTimeSynced = true;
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

void initNtpService() {
  ntpClientUdp.begin(2390);
  if (cfg.ntpServerEnabled) ntpServerUdp.begin(123);
}

void updateNtpAndClock() {
  handleLocalNtpServer();

  static unsigned long lastNtpSyncMs = 0;
  const unsigned long ntpPeriodMs = 1800000UL;
  if (WiFi.status() == WL_CONNECTED && (!state.netTimeSynced || (millis() - lastNtpSyncMs >= ntpPeriodMs))) {
    lastNtpSyncMs = millis();
    syncInternetNtp();
  }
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
