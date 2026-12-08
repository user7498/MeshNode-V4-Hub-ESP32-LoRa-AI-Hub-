#ifndef SENSORS_NTP_H
#define SENSORS_NTP_H

#include "Config.h"
#include <Wire.h>
#include <TinyGPSPlus.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <time.h>

// Выделенные аппаратные интерфейсы, чтобы не конфликтовать со встроенным OLED и LoRa
TwoWire sensorWire = TwoWire(1);
HardwareSerial gpsSerial(1);
TinyGPSPlus gps;

WiFiUDP ntpServerUdp;
WiFiUDP ntpClientUdp;
const uint16_t NTP_PORT = 123;
const uint16_t NTP_CLIENT_LOCAL_PORT = 2390;
const uint32_t SEVENZYYEARS = 2208988800UL;

// Калибровочные коэффициенты BME280
struct BME280Calib {
  uint16_t dig_T1; int16_t dig_T2, dig_T3;
  uint16_t dig_P1; int16_t dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;
  uint8_t  dig_H1, dig_H3; int16_t dig_H2, dig_H4, dig_H5; int8_t dig_H6;
  bool valid = false;
  uint8_t addr = 0x76;
} bmeCal;

bool ahtInitialized = false;
unsigned long lastSensorReadMs = 0;
unsigned long lastNtpClientReqMs = 0;
unsigned long lastSecTickMs = 0;

// Набор эмоций глаз для NTP-экрана (меняются рандомно каждую секунду)
const char* NTP_EYES[] = {
  "^ ^", "v v", "^ v", "v ^", "o o", "- -",
  "> <", "* *", "^ -", "- ^", "O o", "o O",
  "~ ~", "U U", "@ @"
};
const uint8_t NTP_EYES_COUNT = 15;

// ================= ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ВРЕМЕНИ =================

// Получить текущее UTC-время из GPS с учётом прошедших миллисекунд
time_t getCurrentGpsUtc() {
  if (state.gpsEpoch == 0) return 0;
  return state.gpsEpoch + ((millis() - state.lastGpsSyncMs) / 1000);
}

// Получить текущее UTC-время из Интернета с учётом прошедших миллисекунд
time_t getCurrentNetUtc() {
  if (state.netEpoch == 0) return 0;
  return state.netEpoch + ((millis() - state.lastNetSyncMs) / 1000);
}

// Лучшее доступное UTC-время для раздачи по локальному NTP-серверу
time_t getBestUtcEpoch() {
  time_t g = getCurrentGpsUtc();
  if (g > 1700000000) return g;
  time_t n = getCurrentNetUtc();
  if (n > 1700000000) return n;
  return 0;
}

String formatTimeHMS(time_t utcEpoch, bool withSeconds = true) {
  if (utcEpoch < 1700000000) return withSeconds ? "--:--:--" : "--:--";
  time_t localT = utcEpoch + cfg.gmtOffsetSec;
  struct tm *ti = gmtime(&localT);
  char buf[16];
  if (withSeconds) {
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", ti->tm_hour, ti->tm_min, ti->tm_sec);
  } else {
    snprintf(buf, sizeof(buf), "%02d:%02d", ti->tm_hour, ti->tm_min);
  }
  return String(buf);
}

// Конвертация даты/времени из TinyGPSPlus в Unix Epoch (UTC)
time_t gpsToUnixEpoch(TinyGPSDate &d, TinyGPSTime &t) {
  if (!d.isValid() || !t.isValid() || d.year() < 2024) return 0;
  struct tm tm_info = {0};
  tm_info.tm_year = d.year() - 1900;
  tm_info.tm_mon  = d.month() - 1;
  tm_info.tm_mday = d.day();
  tm_info.tm_hour = t.hour();
  tm_info.tm_min  = t.minute();
  tm_info.tm_sec  = t.second();
  // Расчёт дней с 1970-01-01 (UTC без влияния локального TZ)
  int y = d.year();
  int m = d.month();
  int day = d.day();
  if (m <= 2) { y -= 1; m += 12; }
  long era = y / 400;
  long yoe = y - era * 400;
  long doy = (153 * (m - 3) + 2) / 5 + day - 1;
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  long days = era * 146097 + doe - 719468;
  return (time_t)(days * 86400L + t.hour() * 3600L + t.minute() * 60L + t.second());
}

// ================= ДРАЙВЕРЫ BME280 И AHT10 НА ЧИСТОМ WIRE =================

uint8_t bmeRead8(uint8_t reg) {
  sensorWire.beginTransmission(bmeCal.addr);
  sensorWire.write(reg);
  sensorWire.endTransmission();
  sensorWire.requestFrom(bmeCal.addr, (uint8_t)1);
  return sensorWire.available() ? sensorWire.read() : 0;
}

uint16_t bmeRead16LE(uint8_t reg) {
  uint16_t lo = bmeRead8(reg);
  uint16_t hi = bmeRead8(reg + 1);
  return (hi << 8) | lo;
}

bool initBME280() {
  uint8_t addrs[2] = {0x76, 0x77};
  for (uint8_t a : addrs) {
    bmeCal.addr = a;
    if (bmeRead8(0xD0) == 0x60) {
      bmeCal.dig_T1 = bmeRead16LE(0x88);
      bmeCal.dig_T2 = (int16_t)bmeRead16LE(0x8A);
      bmeCal.dig_T3 = (int16_t)bmeRead16LE(0x8C);
      bmeCal.dig_P1 = bmeRead16LE(0x8E);
      bmeCal.dig_P2 = (int16_t)bmeRead16LE(0x90);
      bmeCal.dig_P3 = (int16_t)bmeRead16LE(0x92);
      bmeCal.dig_P4 = (int16_t)bmeRead16LE(0x94);
      bmeCal.dig_P5 = (int16_t)bmeRead16LE(0x96);
      bmeCal.dig_P6 = (int16_t)bmeRead16LE(0x98);
      bmeCal.dig_P7 = (int16_t)bmeRead16LE(0x9A);
      bmeCal.dig_P8 = (int16_t)bmeRead16LE(0x9C);
      bmeCal.dig_P9 = (int16_t)bmeRead16LE(0x9E);
      bmeCal.dig_H1 = bmeRead8(0xA1);
      bmeCal.dig_H2 = (int16_t)bmeRead16LE(0xE1);
      bmeCal.dig_H3 = bmeRead8(0xE3);
      bmeCal.dig_H4 = (int16_t)((bmeRead8(0xE4) << 4) | (bmeRead8(0xE5) & 0x0F));
      bmeCal.dig_H5 = (int16_t)((bmeRead8(0xE6) << 4) | (bmeRead8(0xE5) >> 4));
      bmeCal.dig_H6 = (int8_t)bmeRead8(0xE7);

      sensorWire.beginTransmission(bmeCal.addr);
      sensorWire.write(0xF2); sensorWire.write(0x01); // Hum oversampling x1
      sensorWire.write(0xF4); sensorWire.write(0x27); // Temp/Press x1, Normal mode
      sensorWire.endTransmission();
      bmeCal.valid = true;
      return true;
    }
  }
  bmeCal.valid = false;
  return false;
}

void readBME280(float &tOut, float &hOut, float &pMmHgOut) {
  if (!bmeCal.valid) return;
  sensorWire.beginTransmission(bmeCal.addr);
  sensorWire.write(0xF7);
  sensorWire.endTransmission();
  sensorWire.requestFrom(bmeCal.addr, (uint8_t)8);
  if (sensorWire.available() < 8) return;

  int32_t adc_P = ((uint32_t)sensorWire.read() << 12) | ((uint32_t)sensorWire.read() << 4) | (sensorWire.read() >> 4);
  int32_t adc_T = ((uint32_t)sensorWire.read() << 12) | ((uint32_t)sensorWire.read() << 4) | (sensorWire.read() >> 4);
  int32_t adc_H = ((uint32_t)sensorWire.read() << 8) | sensorWire.read();

  int32_t var1 = ((((adc_T >> 3) - ((int32_t)bmeCal.dig_T1 << 1))) * ((int32_t)bmeCal.dig_T2)) >> 11;
  int32_t var2 = (((((adc_T >> 4) - ((int32_t)bmeCal.dig_T1)) * ((adc_T >> 4) - ((int32_t)bmeCal.dig_T1))) >> 12) * ((int32_t)bmeCal.dig_T3)) >> 14;
  int32_t t_fine = var1 + var2;
  tOut = ((t_fine * 5 + 128) >> 8) / 100.0f;

  int64_t p_var1 = ((int64_t)t_fine) - 128000;
  int64_t p_var2 = p_var1 * p_var1 * (int64_t)bmeCal.dig_P6;
  p_var2 = p_var2 + ((p_var1 * (int64_t)bmeCal.dig_P5) << 17);
  p_var2 = p_var2 + (((int64_t)bmeCal.dig_P4) << 35);
  p_var1 = ((p_var1 * p_var1 * (int64_t)bmeCal.dig_P3) >> 8) + ((p_var1 * (int64_t)bmeCal.dig_P2) << 12);
  p_var1 = (((((int64_t)1) << 47) + p_var1)) * ((int64_t)bmeCal.dig_P1) >> 33;
  if (p_var1 != 0) {
    int64_t p = 1048576 - adc_P;
    p = (((p << 31) - p_var2) * 3125) / p_var1;
    p_var1 = (((int64_t)bmeCal.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    p_var2 = (((int64_t)bmeCal.dig_P8) * p) >> 19;
    p = ((p + p_var1 + p_var2) >> 8) + (((int64_t)bmeCal.dig_P7) << 4);
    float pPa = (float)p / 256.0f;
    pMmHgOut = (pPa / 100.0f) * 0.750062f; // Перевод из гПа в мм рт. ст.
  }

  int32_t v_x1 = (t_fine - ((int32_t)76800));
  v_x1 = (((((adc_H << 14) - (((int32_t)bmeCal.dig_H4) << 20) - (((int32_t)bmeCal.dig_H5) * v_x1)) + ((int32_t)16384)) >> 15) *
         (((((((v_x1 * ((int32_t)bmeCal.dig_H6)) >> 10) * (((v_x1 * ((int32_t)bmeCal.dig_H3)) >> 11) + ((int32_t)32768))) >> 10) + ((int32_t)2097152)) *
         ((int32_t)bmeCal.dig_H2) + 8192) >> 14));
  v_x1 = (v_x1 - (((((v_x1 >> 15) * (v_x1 >> 15)) >> 7) * ((int32_t)bmeCal.dig_H1)) >> 4));
  v_x1 = (v_x1 < 0 ? 0 : (v_x1 > 419430400 ? 419430400 : v_x1));
  hOut = (v_x1 >> 12) / 1024.0f;
}

bool initAHT10() {
  sensorWire.beginTransmission(0x38);
  sensorWire.write(0xE1);
  sensorWire.write(0x08);
  sensorWire.write(0x00);
  if (sensorWire.endTransmission() == 0) {
    delay(20);
    ahtInitialized = true;
    return true;
  }
  ahtInitialized = false;
  return false;
}

bool readAHT10(float &tOut, float &hOut) {
  if (!ahtInitialized) return false;
  sensorWire.beginTransmission(0x38);
  sensorWire.write(0xAC);
  sensorWire.write(0x33);
  sensorWire.write(0x00);
  if (sensorWire.endTransmission() != 0) return false;
  delay(80);
  sensorWire.requestFrom((uint8_t)0x38, (uint8_t)6);
  if (sensorWire.available() < 6) return false;
  uint8_t d[6];
  for (int i = 0; i < 6; i++) d[i] = sensorWire.read();
  if (d[0] & 0x80) return false;

  uint32_t rawH = ((uint32_t)d[1] << 12) | ((uint32_t)d[2] << 4) | (d[3] >> 4);
  uint32_t rawT = (((uint32_t)d[3] & 0x0F) << 16) | ((uint32_t)d[4] << 8) | d[5];
  hOut = ((float)rawH * 100.0f) / 1048576.0f;
  tOut = (((float)rawT * 200.0f) / 1048576.0f) - 50.0f;
  return true;
}

// ================= ИНИЦИАЛИЗАЦИЯ МОДУЛЕЙ =================

void initHardwarePins() {
  if (cfg.relay1Pin > 0) {
    pinMode(cfg.relay1Pin, OUTPUT);
    digitalWrite(cfg.relay1Pin, state.relay1State ? HIGH : LOW);
  }
  if (cfg.relay2Pin > 0) {
    pinMode(cfg.relay2Pin, OUTPUT);
    digitalWrite(cfg.relay2Pin, state.relay2State ? HIGH : LOW);
  }
  if (cfg.buzzerPin > 0) {
    pinMode(cfg.buzzerPin, OUTPUT);
    digitalWrite(cfg.buzzerPin, LOW);
  }
}

void setRelayState(uint8_t num, bool on) {
  if (num == 1) {
    state.relay1State = on;
    if (cfg.relay1Pin > 0) digitalWrite(cfg.relay1Pin, on ? HIGH : LOW);
  } else if (num == 2) {
    state.relay2State = on;
    if (cfg.relay2Pin > 0) digitalWrite(cfg.relay2Pin, on ? HIGH : LOW);
  }
}

void initSensorsAndGps() {
  initHardwarePins();

  // Инициализация шины датчиков
  if ((cfg.bme280Enabled || cfg.aht10Enabled) && cfg.sensorSdaPin > 0 && cfg.sensorSclPin > 0) {
    sensorWire.begin(cfg.sensorSdaPin, cfg.sensorSclPin, 100000);
    if (cfg.bme280Enabled) initBME280();
    if (cfg.aht10Enabled) initAHT10();
  }

  // Инициализация GPS: если движок выключен ИЛИ пин питания == 0 -> модуль обесточен и не опрашивается
  if (cfg.gpsPwrPin > 0) {
    pinMode(cfg.gpsPwrPin, OUTPUT);
    if (cfg.gpsEnabled) {
      digitalWrite(cfg.gpsPwrPin, HIGH); // Подаём питание на GNSS
      gpsSerial.begin(cfg.gpsBaud, SERIAL_8N1, cfg.gpsRxPin, cfg.gpsTxPin);
    } else {
      digitalWrite(cfg.gpsPwrPin, LOW);  // Отключаем питание GNSS
    }
  }

  // Запуск локального NTP-сервера (порт 123) и клиента
  ntpServerUdp.begin(NTP_PORT);
  ntpClientUdp.begin(NTP_CLIENT_LOCAL_PORT);
}

// ================= NTP КЛИЕНТ И ДОМАШНИЙ NTP СЕРВЕР =================

void sendNtpClientRequest() {
  if (WiFi.status() != WL_CONNECTED) return;
  IPAddress ntpIp;
  if (!WiFi.hostByName(cfg.ntpPool, ntpIp)) return;

  uint8_t pkt[48] = {0};
  pkt[0] = 0b11100011; // LI=3, Version=4, Mode=3 (Client)
  ntpClientUdp.beginPacket(ntpIp, 123);
  ntpClientUdp.write(pkt, 48);
  ntpClientUdp.endPacket();
}

void checkNtpClientResponse() {
  int sz = ntpClientUdp.parsePacket();
  if (sz >= 48) {
    uint8_t pkt[48];
    ntpClientUdp.read(pkt, 48);
    uint32_t highWord = word(pkt[40], pkt[41]);
    uint32_t lowWord  = word(pkt[42], pkt[43]);
    uint32_t secsSince1900 = (highWord << 16) | lowWord;
    if (secsSince1900 > SEVENZYYEARS) {
      state.netEpoch = secsSince1900 - SEVENZYYEARS;
      state.lastNetSyncMs = millis();
      state.netTimeSynced = true;
    }
  }
}

// Обработка входящих запросов от устройств домашней сети к нашему NTP-серверу
void handleLocalNtpServer() {
  int sz = ntpServerUdp.parsePacket();
  if (sz >= 48) {
    uint8_t req[48];
    ntpServerUdp.read(req, 48);

    time_t utcNow = getBestUtcEpoch();
    if (utcNow < 1700000000) return; // Пока нет точного времени — не отвечаем ложными данными

    uint8_t resp[48] = {0};
    bool isGpsPrimary = (getCurrentGpsUtc() > 1700000000);

    resp[0] = 0b00100100;             // LI=0, Version=4, Mode=4 (Server)
    resp[1] = isGpsPrimary ? 1 : 2;   // Stratum 1 (от спутников GPS) или Stratum 2 (от сети)
    resp[2] = 6;                      // Poll interval
    resp[3] = 0xEC;                   // Precision (~ -20)

    // Reference ID: "GPS " или "NET "
    if (isGpsPrimary) {
      resp[12] = 'G'; resp[13] = 'P'; resp[14] = 'S'; resp[15] = 0;
    } else {
      resp[12] = 'N'; resp[13] = 'E'; resp[14] = 'T'; resp[15] = 0;
    }

    // Копируем Originate Timestamp из запроса клиента (байты 40..47 -> 24..31)
    memcpy(&resp[24], &req[40], 8);

    uint32_t ntpSecs = (uint32_t)utcNow + SEVENZYYEARS;
    uint32_t subMs = (isGpsPrimary ? (millis() - state.lastGpsSyncMs) : (millis() - state.lastNetSyncMs)) % 1000;
    uint32_t ntpFrac = (uint32_t)((double)subMs / 1000.0 * 4294967296.0);

    auto writeTimestamp = [&](int offset) {
      resp[offset]     = (ntpSecs >> 24) & 0xFF;
      resp[offset + 1] = (ntpSecs >> 16) & 0xFF;
      resp[offset + 2] = (ntpSecs >> 8) & 0xFF;
      resp[offset + 3] = ntpSecs & 0xFF;
      resp[offset + 4] = (ntpFrac >> 24) & 0xFF;
      resp[offset + 5] = (ntpFrac >> 16) & 0xFF;
      resp[offset + 6] = (ntpFrac >> 8) & 0xFF;
      resp[offset + 7] = ntpFrac & 0xFF;
    };

    writeTimestamp(16); // Reference Timestamp
    writeTimestamp(32); // Receive Timestamp
    writeTimestamp(40); // Transmit Timestamp

    ntpServerUdp.beginPacket(ntpServerUdp.remoteIP(), ntpServerUdp.remotePort());
    ntpServerUdp.write(resp, 48);
    ntpServerUdp.endPacket();
  }
}

// ================= ОСНОВНОЙ ЦИКЛ ОБНОВЛЕНИЯ ДАТЧИКОВ, GPS И ЧАСОВ =================

void updateSensorsAndNtp() {
  unsigned long nowMs = millis();

  // 1. Чтение потока GPS (только если включен движок И пин питания > 0)
  if (cfg.gpsEnabled && cfg.gpsPwrPin > 0) {
    while (gpsSerial.available() > 0) {
      gps.encode(gpsSerial.read());
    }
    if (gps.time.isUpdated() && gps.date.isValid()) {
      time_t ep = gpsToUnixEpoch(gps.date, gps.time);
      if (ep > 1700000000) {
        state.gpsEpoch = ep;
        state.lastGpsSyncMs = nowMs;
      }
    }
    if (gps.satellites.isValid()) state.gpsSats = gps.satellites.value();
    if (gps.hdop.isValid()) {
      state.gpsHdop = gps.hdop.hdop();
      state.accuracyMeters = state.gpsHdop * 2.5f; // Примерная погрешность в метрах
    }
    if (gps.location.isValid() && gps.location.age() < 5000) {
      state.gpsHasFix = true;
      if (cfg.coordSource == 0) {
        state.curLat = gps.location.lat();
        state.curLon = gps.location.lng();
        if (gps.altitude.isValid()) state.curAlt = gps.altitude.meters();
      }
    } else {
      state.gpsHasFix = false;
    }
  } else {
    state.gpsHasFix = false;
    state.gpsSats = 0;
  }

  // Если выбран источник координат "Телефон" (1) или "Фиксированные" (2)
  if (cfg.coordSource == 1 || cfg.coordSource == 2) {
    state.curLat = cfg.fixedLat;
    state.curLon = cfg.fixedLon;
    state.curAlt = cfg.fixedAlt;
  }

  // 2. Обработка NTP-сервера (мгновенный ответ в локальную сеть) и клиента
  handleLocalNtpServer();
  checkNtpClientResponse();
  if (WiFi.status() == WL_CONNECTED) {
    if (lastNtpClientReqMs == 0 || (nowMs - lastNtpClientReqMs > (state.netTimeSynced ? 300000UL : 10000UL))) {
      sendNtpClientRequest();
      lastNtpClientReqMs = nowMs;
    }
  }

  // 3. Опрос локальных датчиков BME280 + AHT10 раз в 5 секунд
  if (nowMs - lastSensorReadMs >= 5000) {
    lastSensorReadMs = nowMs;
    float bT = NAN, bH = NAN, bP = NAN;
    float aT = NAN, aH = NAN;

    if (cfg.bme280Enabled && bmeCal.valid) readBME280(bT, bH, bP);
    if (cfg.aht10Enabled && ahtInitialized) readAHT10(aT, aH);

    // Комбинируем показания: давление с BME280, температура/влажность приоритетно с AHT10 (или среднее)
    if (!isnan(bP)) state.homePress = bP;
    if (!isnan(aT) && !isnan(bT)) {
      state.homeTemp = (aT + bT) / 2.0f;
      state.homeHum  = aH;
    } else if (!isnan(aT)) {
      state.homeTemp = aT;
      state.homeHum  = aH;
    } else if (!isnan(bT)) {
      state.homeTemp = bT;
      state.homeHum  = bH;
    }
  }

  // 4. Секундный тик: рандомные глаза для NTP-экрана, Таймер, Будильник и Пищалка
  if (nowMs - lastSecTickMs >= 1000) {
    lastSecTickMs = nowMs;

    // Смена глаз для NTP-экрана каждую секунду случайным образом
    state.ntpEyeStr = NTP_EYES[random(0, NTP_EYES_COUNT)];

    // Обратный отсчёт таймера
    if (state.timerRunning && state.timerRemainingSec > 0) {
      state.timerRemainingSec--;
      if (state.timerRemainingSec == 0) {
        state.timerRunning = false;
        state.timerRinging = true;
        state.facePhraseRuntime = "Таймер завершён!";
      }
    }

    // Проверка будильника
    time_t curUtc = getBestUtcEpoch();
    if (cfg.alarmEnabled && curUtc > 1700000000) {
      time_t localT = curUtc + cfg.gmtOffsetSec;
      struct tm *ti = gmtime(&localT);
      if (ti->tm_hour == cfg.alarmHour && ti->tm_min == cfg.alarmMin && ti->tm_sec == 0) {
        if (state.lastAlarmTriggerMin != ti->tm_min) {
          state.lastAlarmTriggerMin = ti->tm_min;
          state.alarmRinging = true;
          state.facePhraseRuntime = String(cfg.alarmText);
        }
      }
    }

    // Управление зуммером при срабатывании будильника или таймера
    if (cfg.buzzerPin > 0) {
      if (state.alarmRinging || state.timerRinging) {
        digitalWrite(cfg.buzzerPin, !digitalRead(cfg.buzzerPin)); // Прерывистый писк раз в секунду
      } else {
        digitalWrite(cfg.buzzerPin, LOW);
      }
    }
  }
}

#endif
