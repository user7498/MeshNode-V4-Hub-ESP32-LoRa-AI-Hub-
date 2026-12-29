#ifndef DTN_SPOOL_H
#define DTN_SPOOL_H

#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <SD.h>
#include <time.h>
#include "Config.h"
extern void parseMqttServiceEnvelope(const uint8_t* data, size_t len, const char* viaLabel);

// Встроенный облегчённый TCP MQTT-брокер (порт 1883) для работы ESP32 как автономного брокера хранения (MQTT #3 / Failover)
WiFiServer localMqttSrv(1883);
static bool localMqttSrvStarted = false;
struct LocalMqttPeer {
  WiFiClient cli;
  String subTopic;
  bool active = false;
};
static LocalMqttPeer localPeers[6];

fs::FS* getDtnFs() {
  if (SD.cardType() != CARD_NONE) return &SD;
  return getFlashFs();
}

void ensureDirRecursive(fs::FS* fs, const String &path) {
  if (!fs || path.length() <= 1) return;
  int p = 1;
  while (p < (int)path.length()) {
    int sl = path.indexOf('/', p);
    String sub = (sl > 0) ? path.substring(0, sl) : path;
    if (!fs->exists(sub)) fs->mkdir(sub);
    if (sl < 0) break;
    p = sl + 1;
  }
}

String getDtnDayDir(uint32_t epochUtc) {
  time_t loc = (epochUtc > 1700000000UL) ? ((time_t)epochUtc + cfg.gmtOffsetSec) : getActiveLocalTime();
  if (loc < 1700000000L) return "/spool/1970/01/01";
  struct tm ti; gmtime_r(&loc, &ti);
  char b[32];
  snprintf(b, sizeof(b), "/spool/%04d/%02d/%02d", ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday);
  return String(b);
}

// Контроль квоты диска (не более 31 папки дня в месяце, защита свободного места и автоочистка старше dtnKeepDays)
void pruneOldDtnSpool() {
  static unsigned long lastPruneMs = 0;
  if (lastPruneMs > 0 && (millis() - lastPruneMs < 21600000UL)) return; // не чаще 1 раза в 6 часов
  lastPruneMs = millis();
  fs::FS* fs = getDtnFs();
  if (!fs || !fs->exists("/spool")) return;
  bool lowSpace = false;
  if (fs != &SD) {
    size_t tot = isFfatActive ? FFat.totalBytes() : LittleFS.totalBytes();
    size_t used = isFfatActive ? FFat.usedBytes() : LittleFS.usedBytes();
    if (tot > used && (tot - used) < 131072UL) lowSpace = true; // резерв 128 КБ во внутренней памяти
  } else {
    uint64_t tot = SD.totalBytes(), used = SD.usedBytes();
    if (tot > used && (tot - used) < (tot / 10ULL)) lowSpace = true; // резерв 10% на microSD
  }

  time_t nowLoc = getActiveLocalTime();
  if (!lowSpace && (cfg.dtnKeepDays == 0 || nowLoc < 1700000000L)) return;

  File yrDir = fs->open("/spool");
  if (!yrDir || !yrDir.isDirectory()) return;
  String oldestDay = "";
  File yEnt = yrDir.openNextFile();
  while (yEnt) {
    if (yEnt.isDirectory()) {
      String yPath = String(yEnt.path());
      File mDir = fs->open(yPath);
      File mEnt = mDir ? mDir.openNextFile() : File();
      while (mEnt) {
        if (mEnt.isDirectory()) {
          String mPath = String(mEnt.path());
          File dDir = fs->open(mPath);
          File dEnt = dDir ? dDir.openNextFile() : File();
          while (dEnt) {
            if (dEnt.isDirectory()) {
              String dPath = String(dEnt.path());
              if (oldestDay.length() == 0 || dPath < oldestDay) oldestDay = dPath;
            }
            dEnt.close(); dEnt = dDir.openNextFile();
          }
          if (dDir) dDir.close();
        }
        mEnt.close(); mEnt = mDir.openNextFile();
      }
      if (mDir) mDir.close();
    }
    yEnt.close(); yEnt = yrDir.openNextFile();
  }
  yrDir.close();
  if (oldestDay.length() >= 17) {
    // Проверяем возраст самой старой папки /spool/YYYY/MM/DD
    int yr = oldestDay.substring(7, 11).toInt();
    int mo = oldestDay.substring(12, 14).toInt();
    int dy = oldestDay.substring(15, 17).toInt();
    struct tm tOld = {0}; tOld.tm_year = yr - 1900; tOld.tm_mon = mo - 1; tOld.tm_mday = dy;
    time_t oldEp = mktime(&tOld);
    bool expired = (cfg.dtnKeepDays > 0 && nowLoc > oldEp && ((nowLoc - oldEp) > (time_t)cfg.dtnKeepDays * 86400L));
    if (lowSpace || expired) {
      File dd = fs->open(oldestDay);
      File f = dd ? dd.openNextFile() : File();
      while (f) { String fp = String(f.path()); f.close(); fs->remove(fp); f = dd.openNextFile(); }
      if (dd) dd.close();
      fs->rmdir(oldestDay);
    }
  }
}

String dtnEsc(const String &s) {
  String o = s; o.replace("\\", "\\\\"); o.replace("\"", "\\\""); o.replace("\r", ""); o.replace("\n", " "); return o;
}

// Запись пакета в древовидный DTN-архив /spool/ГГГГ/ММ/ДД/<stream>.jsonl с курсорами доставки s1, s2, s3, sl
void recordDtnPacket(const char* streamName, uint32_t pktId, uint32_t origEpoch, const String &srcChan,
                     const String &fromId, const String &toId, const String &txt, const String &b64Env,
                     uint8_t stMq1, uint8_t stMq2, uint8_t stMq3, uint8_t stLora) {
  fs::FS* fs = getDtnFs();
  if (!fs) return;
  pruneOldDtnSpool();
  uint32_t ts = (origEpoch > 1700000000UL) ? origEpoch : (uint32_t)(getActiveLocalTime() - cfg.gmtOffsetSec);
  String dir = getDtnDayDir(ts);
  ensureDirRecursive(fs, dir);
  String fn = dir + "/" + String(streamName) + ".jsonl";
  File f = fs->open(fn, FILE_APPEND);
  if (!f) return;
  String line = "{\"id\":" + String(pktId) + ",\"ts\":" + String(ts) + ",\"src\":\"" + dtnEsc(srcChan) +
                "\",\"from\":\"" + dtnEsc(fromId) + "\",\"to\":\"" + dtnEsc(toId) +
                "\",\"txt\":\"" + dtnEsc(txt) + "\",\"b64\":\"" + dtnEsc(b64Env) +
                "\",\"s1\":" + String(stMq1) + ",\"s2\":" + String(stMq2) +
                ",\"s3\":" + String(stMq3) + ",\"sl\":" + String(stLora) + ",\"rep\":0}";
  f.println(line);
  f.close();
  if (stMq1 == 0 && cfg.mqttEnabled && cfg.mqttBridgeLora) state.dtnPendingMq1++;
  if (stMq2 == 0 && cfg.mqtt2Enabled && cfg.mqtt2BridgeLora) state.dtnPendingMq2++;
  if (stMq3 == 0 && cfg.mqtt3Mode > 0 && cfg.mqtt3BridgeLora) state.dtnPendingMq3++;
}

// Расчёт глубины очереди к отправке в MQTT-брокеры по последним дням
void refreshDtnPendingCounters() {
  fs::FS* fs = getDtnFs();
  if (!fs || !fs->exists("/spool")) return;
  uint32_t p1 = 0, p2 = 0, p3 = 0;
  String todayDir = getDtnDayDir(0);
  const char* files[4] = { "/lora.jsonl", "/mq1.jsonl", "/mq2.jsonl", "/mq3.jsonl" };
  for (int k = 0; k < 4; k++) {
    String fp = todayDir + String(files[k]);
    if (!fs->exists(fp)) continue;
    File f = fs->open(fp, FILE_READ);
    while (f && f.available()) {
      String ln = f.readStringUntil('\n');
      if (ln.indexOf("\"s1\":0") > 0) p1++;
      if (ln.indexOf("\"s2\":0") > 0) p2++;
      if (ln.indexOf("\"s3\":0") > 0) p3++;
    }
    if (f) f.close();
  }
  state.dtnPendingMq1 = p1;
  state.dtnPendingMq2 = p2;
  state.dtnPendingMq3 = p3;
}

// Встроенный лёгкий MQTT 3.1.1 брокер (порт 1883) для автономного островного режима интранета
void publishToLocalBrokerClients(const String &topic, const uint8_t* payload, size_t len) {
  if (!localMqttSrvStarted || len == 0 || len > 512) return;
  uint8_t pkt[600]; size_t p = 0;
  uint16_t tLen = topic.length();
  size_t remLen = 2 + tLen + len;
  pkt[p++] = 0x30; // PUBLISH QoS 0
  size_t rl = remLen;
  do { uint8_t d = rl % 128; rl /= 128; if (rl > 0) d |= 0x80; pkt[p++] = d; } while (rl > 0);
  pkt[p++] = (tLen >> 8) & 0xFF; pkt[p++] = tLen & 0xFF;
  memcpy(&pkt[p], topic.c_str(), tLen); p += tLen;
  memcpy(&pkt[p], payload, len); p += len;
  for (int i = 0; i < 6; i++) {
    if (localPeers[i].active && localPeers[i].cli.connected()) {
      localPeers[i].cli.write(pkt, p);
    }
  }
}

void handleLocalMqttBroker() {
  bool shouldRun = (cfg.mqtt3Mode == 2) || (cfg.mqtt3FailoverPrimary && !state.mqttConnected && !state.mqtt2Connected && WiFi.status() != WL_DISCONNECTED);
  if (!shouldRun) {
    if (localMqttSrvStarted) { localMqttSrv.stop(); localMqttSrvStarted = false; state.localBrokerClients = 0; }
    return;
  }
  if (!localMqttSrvStarted) {
    localMqttSrv.begin();
    localMqttSrvStarted = true;
    addSysLog("MQTT3", "Встроенный мини-брокер хранения запущен на TCP:1883");
  }
  if (localMqttSrv.hasClient()) {
    WiFiClient nc = localMqttSrv.available();
    bool placed = false;
    for (int i = 0; i < 6; i++) {
      if (!localPeers[i].active || !localPeers[i].cli.connected()) {
        if (localPeers[i].cli) localPeers[i].cli.stop();
        localPeers[i].cli = nc; localPeers[i].active = true; localPeers[i].subTopic = "#";
        placed = true; break;
      }
    }
    if (!placed) nc.stop();
  }
  uint16_t cnt = 0;
  for (int i = 0; i < 6; i++) {
    if (!localPeers[i].active) continue;
    if (!localPeers[i].cli.connected()) { localPeers[i].cli.stop(); localPeers[i].active = false; continue; }
    cnt++;
    if (localPeers[i].cli.available() >= 2) {
      uint8_t hdr = localPeers[i].cli.read();
      uint32_t rem = 0, mult = 1; uint8_t b = 0;
      do { if (!localPeers[i].cli.available()) break; b = localPeers[i].cli.read(); rem += (b & 127) * mult; mult *= 128; } while (b & 128);
      if (rem > 640) { localPeers[i].cli.flush(); continue; }
      std::vector<uint8_t> buf(rem);
      size_t rd = (rem > 0) ? localPeers[i].cli.readBytes(buf.data(), rem) : 0;
      uint8_t pType = hdr & 0xF0;
      if (pType == 0x10) { // CONNECT -> CONNACK
        uint8_t ack[4] = { 0x20, 0x02, 0x00, 0x00 }; localPeers[i].cli.write(ack, 4);
      } else if (pType == 0x80 && rd >= 4) { // SUBSCRIBE -> SUBACK
        uint8_t sack[5] = { 0x90, 0x03, buf[0], buf[1], 0x00 }; localPeers[i].cli.write(sack, 5);
      } else if (pType == 0xC0) { // PINGREQ -> PINGRESP
        uint8_t resp[2] = { 0xD0, 0x00 }; localPeers[i].cli.write(resp, 2);
      } else if (pType == 0x30 && rd > 4) { // PUBLISH от локального клиента -> ретрансляция всем + в LoRa/DTN
        uint16_t tl = ((uint16_t)buf[0] << 8) | buf[1];
        if (2 + tl <= rd) {
          String top = ""; for (uint16_t k = 0; k < tl; k++) top += (char)buf[2 + k];
          size_t payOfs = 2 + tl + ((hdr & 0x06) ? 2 : 0);
          if (payOfs < rd) {
            const uint8_t* pData = buf.data() + payOfs;
            size_t pLen = rd - payOfs;
            for (int j = 0; j < 6; j++) {
              if (j != i && localPeers[j].active && localPeers[j].cli.connected()) {
                publishToLocalBrokerClients(top, pData, pLen);
                break;
              }
            }
            parseMqttServiceEnvelope(pData, pLen, "MQTT3");
          }
        }
      } else if (pType == 0xE0) {
        localPeers[i].cli.stop(); localPeers[i].active = false;
      }
    }
  }
  state.localBrokerClients = cnt;
}

#endif