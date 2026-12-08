#include <Arduino.h>
#include <WiFi.h>
#include "Config.h"
#include "Sensors.h"
#include "NTP_Clock.h"
#include "AI_Bridge.h"
#include "LoRa_Mesh.h"
#include "Weather.h"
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
    Serial.println("[WIFI] Not connected. USB commands: wifi <SSID> <PASS>, ip, ap, reboot");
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
      ssid.trim(); pass.trim();
      strlcpy(cfg.wifiSsid, ssid.c_str(), sizeof(cfg.wifiSsid));
      strlcpy(cfg.wifiPass, pass.c_str(), sizeof(cfg.wifiPass));
      saveConfig();
      setupWifi();
    }
  } else if (line == "ip") {
    Serial.println("[USB] IP: " + state.ipAddress);
  } else if (line == "ap") {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(cfg.apSsid, cfg.apPass);
    state.ipAddress = WiFi.softAPIP().toString();
  } else if (line == "reboot") {
    delay(200);
    ESP.restart();
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  loadConfig();
  setupWifi();
  initSensorsAndGps();
  initNtpService();

  if (WiFi.status() == WL_CONNECTED) {
    syncInternetNtp();
  }

  initLoraModule();
  initDisplays();
  initWebServer();
}

void loop() {
  handleUsbSerialCommands();
  handleWebServer();
  updateSensorsAndGps();
  updateNtpAndClock();
  updateLoraMesh();
  updateInternetWeather();
  updateDisplays();
}
