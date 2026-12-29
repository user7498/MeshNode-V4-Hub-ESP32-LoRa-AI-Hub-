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

fs::FS* getDiskFs(const String &drv) {
  if (drv == "sd" && sdReady) return &SD;
  fs::FS* fs = getFlashFs();
  if (fs) lfsReady = true;
  return fs;
}

void ensureBaseDirs(fs::FS *fs) {
  if (!fs) return;
  if (!fs->exists("/logs")) fs->mkdir("/logs");
  if (!fs->exists("/maps")) fs->mkdir("/maps");
  if (!fs->exists("/audio")) fs->mkdir("/audio");
}

void initStorageModules() {
  fs::FS* fs = getFlashFs();
  if (fs) {
    lfsReady = true;
    ensureBaseDirs(fs);
    if (!fs->exists("/error.log")) {
      File ef = fs->open("/error.log", FILE_WRITE);
      if (ef) { ef.println("=== ЖУРНАЛ ОШИБОК ШИН И СИСТЕМЫ (/error.log) ==="); ef.close(); }
    }
  } else {
    Serial.println("[ERR] Ошибка монтирования LittleFS и FFat!");
  }

  if (cfg.sdCsPin > 0 && cfg.sdCsPin != 255) {
    sdSpi.begin(cfg.loraSckPin, cfg.loraMisoPin, cfg.loraMosiPin, cfg.sdCsPin);
    if (SD.begin(cfg.sdCsPin, sdSpi, 4000000)) { sdReady = true; ensureBaseDirs(&SD); }
    else { logErrorFile("SD", "Не удалось смонтировать microSD на CS=" + String(cfg.sdCsPin)); }
  }
}

void writeAuditRecord(const String &rec) {
  time_t loc = getActiveLocalTime();
  char fn[32] = "/logs/0000-00-00.txt";
  if (loc > 0) {
    struct tm ti; gmtime_r(&loc, &ti);
    snprintf(fn, sizeof(fn), "/logs/%04d-%02d-%02d.txt", ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday);
  }
  fs::FS *fs = sdReady ? (fs::FS*)&SD : getFlashFs();
  if (!fs) return;
  File f = fs->open(fn, FILE_APPEND);
  if (f) { f.println(rec); f.close(); }
}

bool copyFileCrossDisk(const String &srcDrv, const String &srcPath, const String &dstDrv, const String &dstPath, bool moveMode) {
  fs::FS *sFs = getDiskFs(srcDrv), *dFs = getDiskFs(dstDrv);
  if (!sFs || !dFs || !sFs->exists(srcPath)) return false;
  if (sFs == dFs && moveMode) return sFs->rename(srcPath, dstPath);
  File in = sFs->open(srcPath, FILE_READ);
  if (!in || in.isDirectory()) { if (in) in.close(); return false; }
  File out = dFs->open(dstPath, FILE_WRITE);
  if (!out) { in.close(); return false; }
  uint8_t buf[512];
  while (in.available()) { size_t n = in.read(buf, sizeof(buf)); out.write(buf, n); }
  in.close(); out.close();
  if (moveMode) sFs->remove(srcPath);
  return true;
}

String getStorageDirJson(const String &drv, String dirPath) {
  if (!lfsReady && getFlashFs() != nullptr) lfsReady = true;
  if (!dirPath.startsWith("/")) dirPath = "/" + dirPath;
  size_t lTot = 0, lUsed = 0;
  if (lfsReady) {
    lTot = isFfatActive ? FFat.totalBytes() : LittleFS.totalBytes();
    lUsed = isFfatActive ? FFat.usedBytes() : LittleFS.usedBytes();
  }
  uint64_t sTot = sdReady ? SD.totalBytes() : 0, sUsed = sdReady ? SD.usedBytes() : 0;
  uint32_t sramTot = ESP.getHeapSize(), sramFree = ESP.getFreeHeap();
  uint32_t psramTot = ESP.getPsramSize(), psramFree = ESP.getFreePsram();
  String j = "{\"sram\":" + String(sramFree) + ",\"sramTot\":" + String(sramTot) +
             ",\"psram\":" + String(psramFree) + ",\"psramTot\":" + String(psramTot) +
             ",\"lfsOk\":" + String(lfsReady ? 1 : 0) + ",\"lfsUsed\":" + String(lUsed) + ",\"lfsTot\":" + String(lTot) +
             ",\"sdOk\":" + String(sdReady ? 1 : 0) + ",\"sdUsed\":" + String((uint32_t)(sUsed / 1024ULL)) +
             ",\"sdTot\":" + String((uint32_t)(sTot / 1024ULL)) + ",\"items\":[";
  fs::FS *fs = getDiskFs(drv);
  if (fs) {
    File root = fs->open(dirPath);
    if (root && root.isDirectory()) {
      File f = root.openNextFile(); bool first = true;
      while (f) {
        String rawNm = String(f.name());
        int sl = rawNm.lastIndexOf('/');
        String nm = (sl >= 0) ? rawNm.substring(sl + 1) : rawNm;
        if (nm.length() > 0) {
          if (!first) j += ",";
          String fullP = (dirPath == "/" ? "" : dirPath) + "/" + nm;
          bool isSys = (fullP == "/config.json" || fullP == "/config.bak" || fullP == "/nodedb.json" ||
                        fullP == "/error.log" || fullP == "/error.old" || fullP == "/power_log.csv" ||
                        fullP.startsWith("/maps") || fullP.startsWith("/faces") || fullP.startsWith("/logs"));
          bool isHid = nm.startsWith(".");
          bool isRo = (fullP == "/config.bak");
          String attr = String(isSys ? "S" : "") + String(isRo ? "R" : "RW") + String(isHid ? "H" : "");
          j += "{\"n\":\"" + nm + "\",\"d\":" + String(f.isDirectory() ? 1 : 0) + ",\"s\":" + String(f.size()) +
               ",\"t\":" + String((uint32_t)f.getLastWrite()) + ",\"a\":\"" + attr + "\",\"sys\":" + String(isSys ? 1 : 0) + "}";
          first = false;
        }
        f = root.openNextFile();
      }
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
