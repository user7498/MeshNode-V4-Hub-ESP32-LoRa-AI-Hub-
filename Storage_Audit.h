#ifndef STORAGE_AUDIT_H
#define STORAGE_AUDIT_H

#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include <SD.h>
#include <SPI.h>
#include "Config.h"
#include "NTP_Clock.h"

static bool lfsReady = false, sdReady = false;
SPIClass sdSpi(FSPI);

void initStorageModules() {
  if (LittleFS.begin(true)) lfsReady = true;
  if (cfg.sdCsPin > 0 && cfg.sdCsPin != 255) {
    sdSpi.begin(cfg.loraSckPin, cfg.loraMisoPin, cfg.loraMosiPin, cfg.sdCsPin);
    if (SD.begin(cfg.sdCsPin, sdSpi, 4000000)) sdReady = true;
  }
}

void writeAuditRecord(const String &rec) {
  time_t loc = getActiveLocalTime();
  char fn[24] = "/audit_0000-00-00.txt";
  if (loc > 0) {
    struct tm ti; gmtime_r(&loc, &ti);
    snprintf(fn, sizeof(fn), "/%04d-%02d-%02d.txt", ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday);
  }
  fs::FS &fsRef = sdReady ? (fs::FS &)SD : (fs::FS &)LittleFS;
  if (!sdReady && !lfsReady) return;
  File f = fsRef.open(fn, FILE_APPEND);
  if (f) { f.println(rec); f.close(); }
}

String getStorageStatsJson() {
  size_t lTot = lfsReady ? LittleFS.totalBytes() : 0, lUsed = lfsReady ? LittleFS.usedBytes() : 0;
  uint64_t sTot = sdReady ? SD.totalBytes() : 0, sUsed = sdReady ? SD.usedBytes() : 0;
  String j = "{\"sram\":" + String(ESP.getFreeHeap()) + ",\"psram\":" + String(ESP.getFreePsram()) +
             ",\"lfsOk\":" + String(lfsReady ? 1 : 0) + ",\"lfsUsed\":" + String(lUsed) + ",\"lfsTot\":" + String(lTot) +
             ",\"sdOk\":" + String(sdReady ? 1 : 0) + ",\"sdUsed\":" + String((uint32_t)(sUsed / 1024ULL)) +
             ",\"sdTot\":" + String((uint32_t)(sTot / 1024ULL)) + ",\"files\":[";
  fs::FS &fsRef = sdReady ? (fs::FS &)SD : (fs::FS &)LittleFS;
  if (sdReady || lfsReady) {
    File root = fsRef.open("/");
    File file = root.openNextFile();
    bool first = true;
    while (file) {
      if (!file.isDirectory()) {
        if (!first) j += ",";
        j += "{\"n\":\"" + String(file.name()) + "\",\"s\":" + String(file.size()) + "}";
        first = false;
      }
      file = root.openNextFile();
    }
  }
  return j + "]}";
}

String normalizeRuPhone(String raw, String &normOut) {
  String d = "";
  for (size_t i = 0; i < raw.length(); i++) if (isDigit(raw[i])) d += raw[i];
  if (d.length() == 10 && d[0] == '9') d = "7" + d;
  else if (d.length() == 11 && d[0] == '8') d[0] = '7';
  if (d.length() != 11 || d[0] != '7') return "";
  normOut = "+7-" + d.substring(1, 4) + "-" + d.substring(4, 7) + "-" + d.substring(7, 9) + "-" + d.substring(9, 11);
  return normOut + " (ориг: " + raw + ")";
}

bool isAdminUnlocked() {
  if (!cfg.guestPortalEnabled) return true;
  return (state.adminUnlockedUntilMs > millis());
}

void tryUnlockAdminByLora(int rssi, const String &msgText) {
  if (strlen(cfg.adminKey) == 0) return;
  if (rssi >= cfg.adminRssiMin && msgText.indexOf(String(cfg.adminKey)) >= 0) {
    state.adminUnlockedUntilMs = millis() + 1800000UL;
    addSysLog("ADMIN", "Админка разблокирована на 30 мин (RSSI=" + String(rssi) + ")");
  }
}
#endif
