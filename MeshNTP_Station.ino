#include <Arduino.h>
#include <WiFi.h>
#include "Config.h"
#include "Sensors_NTP.h"
#include "LoRa_Weather.h"
#include "Display_UI.h"
#include "Web_Portal.h"

SystemConfig cfg;
SystemState state;
Preferences prefs;

unsigned long lastWifiCheckMs = 0;
String serialCmdBuffer = "";

void setupWifi() {
  // Только режим клиента (WIFI_STA), без поднятия точки доступа
  WiFi.mode(WIFI_STA);

  if (strlen(cfg.wifiSsid) > 0 && strcmp(cfg.wifiSsid, "ВАШ_WIFI_SSID") != 0) {
    WiFi.begin(cfg.wifiSsid, cfg.wifiPass);
    Serial.print("[WIFI] Connecting to " + String(cfg.wifiSsid));
    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 12000) {
      delay(250);
      Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
      state.ipAddress = WiFi.localIP().toString();
      Serial.println("[WIFI] Connected! IP: " + state.ipAddress);
    } else {
      state.ipAddress = "NO_WIFI (USB)";
      Serial.println("[WIFI] Router unreachable. Use USB cable (type 'help').");
    }
  } else {
    state.ipAddress = "SET_WIFI (USB)";
    Serial.println("[WIFI] Wi-Fi not configured! Set DEFAULT_WIFI_SSID in Config.h or type: wifi <SSID> <PASS>");
  }
}

// Обработка резервного управления по USB-кабелю (Serial)
void handleUsbSerialCommands() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      serialCmdBuffer.trim();
      if (serialCmdBuffer.length() > 0) {
        if (serialCmdBuffer == "help") {
          Serial.println("=== USB Fallback Commands ===");
          Serial.println("wifi <SSID> <PASS>  - Set Wi-Fi & save");
          Serial.println("ip                  - Show network status");
          Serial.println("reboot              - Restart board");
        } else if (serialCmdBuffer == "ip") {
          Serial.println("IP: " + state.ipAddress + " | RSSI: " + String(WiFi.RSSI()) + " dBm");
        } else if (serialCmdBuffer == "reboot") {
          Serial.println("Rebooting...");
          delay(200);
          ESP.restart();
        } else if (serialCmdBuffer.startsWith("wifi ")) {
          String args = serialCmdBuffer.substring(5);
          int sp = args.indexOf(' ');
          if (sp > 0) {
            String newSsid = args.substring(0, sp);
            String newPass = args.substring(sp + 1);
            strlcpy(cfg.wifiSsid, newSsid.c_str(), sizeof(cfg.wifiSsid));
            strlcpy(cfg.wifiPass, newPass.c_str(), sizeof(cfg.wifiPass));
            saveConfig();
            Serial.println("[USB] Saved Wi-Fi: " + newSsid + ". Connecting...");
            setupWifi();
          } else {
            Serial.println("[ERR] Usage: wifi MyRouterSSID MyPassword");
          }
        } else {
          Serial.println("[ERR] Unknown command. Type 'help'.");
        }
      }
      serialCmdBuffer = "";
    } else {
      serialCmdBuffer += c;
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  // 1. Загрузка сохранённых настроек из флеш-памяти
  loadConfig();

  // 2. Инициализация Wi-Fi (строго режим клиента STA; резерв — USB-кабель)
  setupWifi();

  // 3. Запуск датчиков (BME280/AHT10), GPS, реле и локального NTP-сервера
  initSensorsAndGps();

  // 4. Запуск радиомодуля LoRa (SX1262)
  initLoraModule();

  // 5. Инициализация встроенного и внешнего экранов / UART-Bridge
  initDisplays();

  // 6. Запуск веб-интерфейса на порту 80
  initWebServer();

  Serial.println("System booted. Type 'help' in Serial Monitor for USB commands.");
}

void loop() {
  unsigned long nowMs = millis();

  // Проверка команд по USB-кабелю
  handleUsbSerialCommands();

  // Контроль IP-адреса и переподключения Wi-Fi раз в 15 секунд
  if (nowMs - lastWifiCheckMs >= 15000) {
    lastWifiCheckMs = nowMs;
    if (WiFi.status() == WL_CONNECTED) {
      state.ipAddress = WiFi.localIP().toString();
    } else if (strlen(cfg.wifiSsid) > 0 && strcmp(cfg.wifiSsid, "ВАШ_WIFI_SSID") != 0) {
      state.ipAddress = "NO_WIFI (USB)";
      WiFi.reconnect();
    }
  }

  // Обновление всех подсистем
  updateSensorsAndNtp();
  updateLoraAndWeather();
  updateDisplays();
  handleWebServer();

  delay(2);
}
