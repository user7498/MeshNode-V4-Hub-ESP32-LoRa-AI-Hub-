#ifndef WEATHER_H
#define WEATHER_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "Config.h"

void fetchInternetWeather() {
  if (WiFi.status() != WL_CONNECTED) return;
  state.ledTempFlashUntil = millis() + 80UL;

  HTTPClient http;
  String url = "http://api.open-meteo.com/v1/forecast?latitude=" + String(state.curLat, 4) +
               "&longitude=" + String(state.curLon, 4) +
               "&current=temperature_2m,relative_humidity_2m,surface_pressure,weather_code,wind_speed_10m,wind_direction_10m&wind_speed_unit=ms";
  http.begin(url);
  http.setTimeout(4000);
  int httpCode = http.GET();
  if (httpCode == 200) {
    String payload = http.getString();
    int curIdx = payload.indexOf("\"current\":");
    if (curIdx > 0) {
      String sub = payload.substring(curIdx);
      int tIdx  = sub.indexOf("\"temperature_2m\":");
      int hIdx  = sub.indexOf("\"relative_humidity_2m\":");
      int pIdx  = sub.indexOf("\"surface_pressure\":");
      int wIdx  = sub.indexOf("\"weather_code\":");
      int wsIdx = sub.indexOf("\"wind_speed_10m\":");
      int wdIdx = sub.indexOf("\"wind_direction_10m\":");
      if (tIdx > 0)  state.netTemp = sub.substring(tIdx + 17).toFloat();
      if (hIdx > 0)  state.netHum  = sub.substring(hIdx + 23).toFloat();
      if (pIdx > 0)  state.netPress = sub.substring(pIdx + 19).toFloat() * 0.750062f;
      if (wIdx > 0)  state.netWeatherCode = sub.substring(wIdx + 15).toInt();
      if (wsIdx > 0) state.netWindSpeed = sub.substring(wsIdx + 17).toFloat();
      if (wdIdx > 0) state.netWindDir = sub.substring(wdIdx + 21).toInt();
      state.weatherOk = true;
    }
  }
  http.end();
}

void updateInternetWeather() {
  static unsigned long lastWeatherMs = 0;
  unsigned long retryInterval = state.weatherOk ? 600000UL : 20000UL;
  if (WiFi.status() == WL_CONNECTED && (millis() - lastWeatherMs >= retryInterval || lastWeatherMs == 0)) {
    lastWeatherMs = millis();
    fetchInternetWeather();
  }
}

#endif
