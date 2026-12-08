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

void setupWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);

  if (strlen(cfg.wifiSsid) > 0) {
    Serial.printf("[WIFI] Connecting to %s", cfg.wifiSsid);
    WiFi.begin(cfg.wifiSsid, cfg.wifiPass);
    unsigned long startMs = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startMs < 15000) {
      delay(300);
      Serial.print(".");
    }
    Serial.println();
  }

  if (WiFi.status() == WL_CONNECTED) {
    state.ipAddress = WiFi.localIP().toString();
    Serial.println("[WIFI] Connected! IP: " + state.ipAddress);
  } else {
    state.ipAddress = "Offline (USB)";
    Serial.println("[WIFI] Not connected. Use USB Serial commands:");
    Serial.println("  wifi <SSID> <PASS>  - Set Wi-Fi & save");
    Serial.println("  ip                  - Show network status");
    Serial.println("  ap                  - Enable emergency Wi-Fi AP");
    Serial.println("  reboot              - Restart board");
  }
}

void handleUsbSerialCommands() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;

  if (line.startsWith("wifi ")) {
    int sp = line.indexOf(' ', 5);
    if (sp > 5) {
      String ssid = line.substring(5, sp);
      String pass = line.substring(sp + 1);
      ssid.trim();
      pass.trim();
      strlcpy(cfg.wifiSsid, ssid.c_str(), sizeof(cfg.wifiSsid));
      strlcpy(cfg.wifiPass, pass.c_str(), sizeof(cfg.wifiPass));
      saveConfig();
      Serial.println("[USB] Wi-Fi saved: " + ssid + ". Connecting...");
      setupWifi();
    } else {
      Serial.println("[USB] Format: wifi <SSID> <PASS>");
    }
  } else if (line == "ip") {
    Serial.println("[USB] Wi-Fi status: " + String(WiFi.status() == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED") + ", IP: " + state.ipAddress);
  } else if (line == "ap") {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(cfg.apSsid, cfg.apPass);
    state.ipAddress = WiFi.softAPIP().toString();
    Serial.println("[USB] Emergency AP started: " + String(cfg.apSsid) + " (" + state.ipAddress + ")");
  } else if (line == "reboot") {
    Serial.println("[USB] Rebooting...");
    delay(200);
    ESP.restart();
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== MESH + NTP + AI NODE STARTING ===");

  loadConfig();
  setupWifi();
  initSensorsAndGps();

  if (WiFi.status() == WL_CONNECTED) {
    syncInternetNtp();
  }

  initLoraModule();
  initDisplays();
  initWebServer();

  Serial.println("=== SYSTEM READY ===");
}

void loop() {
  handleUsbSerialCommands();
  handleWebServer();
  updateSensorsAndGps();
  updateNtpAndClock();
  updateLoraAndWeather();
  updateDisplays();
}
