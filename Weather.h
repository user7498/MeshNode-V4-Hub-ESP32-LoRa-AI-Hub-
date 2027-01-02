#ifndef WEATHER_H
#define WEATHER_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <LittleFS.h>
#include "Config.h"

void ensureDefaultWeatherSrc() {
  if (!state.weatherSrc.empty()) return;
  fs::FS* fs = getFlashFs();
  if (fs && fs->exists("/config/weather_src.json")) {
    File f = fs->open("/config/weather_src.json", FILE_READ);
    if (f) {
      String s = f.readString(); f.close();
      int p = 0;
      auto gS = [&](const String &o, const char* k) -> String {
        String key = "\"" + String(k) + "\":\""; int i = o.indexOf(key); if (i < 0) return "";
        i += key.length(); int e = o.indexOf("\"", i); return (e > i) ? o.substring(i, e) : "";
      };
      auto gN = [&](const String &o, const char* k) -> double {
        String key = "\"" + String(k) + "\":"; int i = o.indexOf(key); if (i < 0) return 0.0;
        i += key.length(); return atof(o.substring(i, i + 20).c_str());
      };
      while (p < (int)s.length() && state.weatherSrc.size() < 10) {
        int b1 = s.indexOf('{', p); if (b1 < 0) break;
        int b2 = s.indexOf('}', b1); if (b2 < 0) break;
        String o = s.substring(b1, b2 + 1); p = b2 + 1;
        WeatherSrcSlot ws;
        ws.provider = (uint8_t)gN(o, "pr");
        String ct = gS(o, "ct"); if (ct.length() > 0) strlcpy(ws.city, ct.c_str(), sizeof(ws.city));
        String ak = gS(o, "ak"); strlcpy(ws.apiKey, ak.c_str(), sizeof(ws.apiKey));
        ws.lat = gN(o, "lat"); ws.lon = gN(o, "lon");
        if (fabs(ws.lat) < 0.01 && fabs(ws.lon) < 0.01) { ws.lat = 55.7558; ws.lon = 37.6173; }
        ws.useGps = ((int)gN(o, "gps") != 0);
        ws.onScreen = ((int)gN(o, "scr") != 0);
        ws.useProxy = ((int)gN(o, "prx") != 0);
        state.weatherSrc.push_back(ws);
      }
    }
  }
  if (state.weatherSrc.empty()) {
    WeatherSrcSlot defW;
    defW.provider = 0; strlcpy(defW.city, "Москва", sizeof(defW.city));
    defW.lat = 55.7558; defW.lon = 37.6173; defW.useGps = false; defW.onScreen = true; defW.useProxy = false;
    state.weatherSrc.push_back(defW);
  }
}

void saveWeatherSrcFile() {
  fs::FS* fs = getFlashFs();
  if (!fs) return;
  if (!fs->exists("/config")) fs->mkdir("/config");
  File f = fs->open("/config/weather_src.json", FILE_WRITE);
  if (!f) return;
  f.print("[");
  for (size_t i = 0; i < state.weatherSrc.size() && i < 10; i++) {
    if (i > 0) f.print(",");
    String ct = String(state.weatherSrc[i].city); ct.replace("\"", "'");
    String ak = String(state.weatherSrc[i].apiKey); ak.replace("\"", "'");
    f.printf("{\"pr\":%u,\"ct\":\"%s\",\"ak\":\"%s\",\"lat\":%.6f,\"lon\":%.6f,\"gps\":%d,\"scr\":%d,\"prx\":%d}",
      state.weatherSrc[i].provider, ct.c_str(), ak.c_str(), state.weatherSrc[i].lat, state.weatherSrc[i].lon,
      state.weatherSrc[i].useGps ? 1 : 0, state.weatherSrc[i].onScreen ? 1 : 0, state.weatherSrc[i].useProxy ? 1 : 0);
  }
  f.print("]"); f.close();
}

float wFindNum(const String &js, const char* key) {
  String k = "\"" + String(key) + "\":"; int i = js.indexOf(k); if (i < 0) return NAN;
  i += k.length(); while (i < (int)js.length() && (js[i] == ' ' || js[i] == '"')) i++;
  if (i >= (int)js.length() || (!isdigit(js[i]) && js[i] != '-' && js[i] != '.')) return NAN;
  return atof(js.substring(i, i + 16).c_str());
}

void fetchSingleWeatherSlot(WeatherSrcSlot &ws) {
  double qLat = ws.useGps ? state.curLat : ws.lat;
  double qLon = ws.useGps ? state.curLon : ws.lon;
  if (fabs(qLat) < 0.01 && fabs(qLon) < 0.01) { qLat = 55.7558; qLon = 37.6173; }
  auto sanitizeCity = [](const String &in) -> String {
    const char* ru[] = {"А","Б","В","Г","Д","Е","Ё","Ж","З","И","Й","К","Л","М","Н","О","П","Р","С","Т","У","Ф","Х","Ц","Ч","Ш","Щ","Ъ","Ы","Ь","Э","Ю","Я",
                        "а","б","в","г","д","е","ё","ж","з","и","й","к","л","м","н","о","п","р","с","т","у","ф","х","ц","ч","ш","щ","ъ","ы","ь","э","ю","я"};
    const char* en[] = {"A","B","V","G","D","E","Yo","Zh","Z","I","Y","K","L","M","N","O","P","R","S","T","U","F","Kh","Ts","Ch","Sh","Sch","","Y","","E","Yu","Ya",
                        "a","b","v","g","d","e","yo","zh","z","i","y","k","l","m","n","o","p","r","s","t","u","f","kh","ts","ch","sh","sch","","y","","e","yu","ya"};
    String s = in;
    for (int i = 0; i < 66; i++) s.replace(ru[i], en[i]);
    String out = "";
    for (size_t i = 0; i < s.length(); i++) {
      char c = s[i];
      if (isalnum(c) || c == '-' || c == '_') out += c;
      else if (c == ' ') out += '+';
    }
    return out.length() > 0 ? out : String("Moscow");
  };
  HTTPClient http; http.setConnectTimeout(1800); http.setTimeout(2200);
  http.setUserAgent("curl/7.81.0");
  String pr = "http:"; pr += "//";
  String url = "", keyStr = String(ws.apiKey); keyStr.trim();
  String sLat = String(qLat, 4); sLat.replace(",", ".");
  String sLon = String(qLon, 4); sLon.replace(",", ".");
  String sCity = sanitizeCity(String(ws.city));
  String hOm = "api.open-meteo"; hOm += ".com";
  String hYa = "api.weather.yandex"; hYa += ".ru";
  String hWa = "api.weatherapi"; hWa += ".com";
  String hWt = "wttr"; hWt += ".in";
  String hGm = "api.gismeteo"; hGm += ".net";
  String hOw = "api.openweathermap"; hOw += ".org";
  String hMs = "api.msn"; hMs += ".com";
  if (ws.provider == 6 && keyStr.startsWith("http")) {
    url = keyStr;
    url.replace("{lat}", sLat); url.replace("{lon}", sLon); url.replace("{city}", sCity);
  } else if (ws.provider == 1 && keyStr.length() > 4) {
    url = pr + hYa + "/v2/forecast?lat=" + sLat + "&lon=" + sLon + "&limit=1";
  } else if (ws.provider == 2 && keyStr.length() > 4) {
    url = pr + hWa + "/v1/current.json?key=" + keyStr + "&q=" + sLat + "," + sLon;
  } else if (ws.provider == 3) {
    url = pr + hWt + "/" + sLat + "," + sLon + "?format=%25t|%25h|%25P|%25w";
  } else if (ws.provider == 4 && keyStr.length() > 4) {
    url = pr + hGm + "/v2/weather/current/?latitude=" + sLat + "&longitude=" + sLon;
  } else if (ws.provider == 5 && keyStr.length() > 4) {
    url = pr + hOw + "/data/2.5/weather?lat=" + sLat + "&lon=" + sLon + "&units=metric&appid=" + keyStr;
  } else if (ws.provider == 7) {
    url = pr + hMs + "/weather/current?lat=" + sLat + "&lon=" + sLon + "&units=C&apikey=OkWqH0GAIA1x80000000000000000000";
  } else {
    url = pr + hOm + "/v1/forecast?latitude=" + sLat + "&longitude=" + sLon +
          "&current=temperature_2m,relative_humidity_2m,surface_pressure,weather_code,wind_speed_10m,wind_direction_10m&wind_speed_unit=ms";
  }

  String pl = ""; int code = -1;
  bool viaPrx = (ws.useProxy || ((cfg.proxyRouteMask & 0x40) != 0)) && (cfg.proxyType > 0 && strlen(cfg.proxyHost) > 0 && cfg.proxyPort > 0);
  if (viaPrx && url.startsWith("http://")) {
    String rest = url.substring(7);
    int sl = rest.indexOf('/');
    String host = (sl > 0) ? rest.substring(0, sl) : rest;
    String path = (sl > 0) ? rest.substring(sl) : "/";
    WiFiClient pCli;
    if (connectViaProxy(pCli, host.c_str(), 80, 2000)) {
      String req = "GET " + path + " HTTP/1.0\r\nHost: " + host + "\r\nUser-Agent: curl/7.81.0\r\n";
      if (ws.provider == 1 && keyStr.length() > 4) req += "X-Yandex-API-Key: " + keyStr + "\r\n";
      if (ws.provider == 4 && keyStr.length() > 4) req += "X-Gismeteo-Token: " + keyStr + "\r\n";
      req += "Connection: close\r\n\r\n";
      pCli.print(req);
      unsigned long t0 = millis();
      while (millis() - t0 < 2500 && !pCli.available()) delay(5);
      String stLn = pCli.readStringUntil('\n');
      if (stLn.indexOf(" 200") > 0) code = 200;
      while (pCli.connected() || pCli.available()) {
        String hLn = pCli.readStringUntil('\n');
        if (hLn == "\r" || hLn.length() == 0) break;
      }
      if (code == 200) pl = pCli.readString();
      pCli.stop();
    }
  } else {
    if (!http.begin(url)) return;
    if (ws.provider == 1 && keyStr.length() > 4) http.addHeader("X-Yandex-API-Key", keyStr);
    if (ws.provider == 4 && keyStr.length() > 4) http.addHeader("X-Gismeteo-Token", keyStr);
    code = http.GET();
    if (code == 200) pl = http.getString();
    http.end();
  }
  if (code == 200 && pl.length() > 0) {

    if (ws.provider == 3 && pl.indexOf('|') > 0 && pl.indexOf('{') < 0) {
      int p1 = pl.indexOf('|'), p2 = pl.indexOf('|', p1 + 1), p3 = pl.indexOf('|', p2 + 1);
      if (p1 > 0 && p2 > p1 && p3 > p2) {
        String st = pl.substring(0, p1); st.replace("+", ""); st.replace("°C", ""); st.trim();
        String sh = pl.substring(p1 + 1, p2); sh.replace("%", ""); sh.trim();
        String sp = pl.substring(p2 + 1, p3); sp.replace("hPa", ""); sp.trim();
        String sw = pl.substring(p3 + 1); sw.trim();
        String swNum = ""; for (size_t k = 0; k < sw.length(); k++) if (isdigit(sw[k]) || sw[k] == '.') swNum += sw[k];
        ws.temp = st.toFloat(); ws.hum = sh.toFloat();
        float pv = sp.toFloat(); ws.press = (pv > 850.0f) ? (pv * 0.750062f) : pv;
        ws.windSpd = swNum.length() > 0 ? (swNum.toFloat() / 3.6f) : NAN;
        ws.windDir = 0; ws.wCode = 2; ws.ok = true;
      }
      http.end(); return;
    }
    int curIdx = pl.indexOf("\"current\":"); if (curIdx < 0) curIdx = pl.indexOf("\"fact\":"); if (curIdx < 0) curIdx = pl.indexOf("\"current_condition\":");
    String sub = (curIdx > 0) ? pl.substring(curIdx) : pl;
    float t = wFindNum(sub, "temperature_2m"); if (isnan(t)) t = wFindNum(sub, "temp"); if (isnan(t)) t = wFindNum(sub, "temp_c"); if (isnan(t)) t = wFindNum(sub, "temp_C");
    float h = wFindNum(sub, "relative_humidity_2m"); if (isnan(h)) h = wFindNum(sub, "humidity");
    float p = wFindNum(sub, "surface_pressure"); if (isnan(p)) p = wFindNum(sub, "pressure_mm"); if (isnan(p)) p = wFindNum(sub, "pressure_mb"); if (isnan(p)) p = wFindNum(sub, "pressure");
    if (!isnan(p) && p > 850.0f) p *= 0.750062f;
    float wS = wFindNum(sub, "wind_speed_10m"); if (isnan(wS)) wS = wFindNum(sub, "wind_speed"); if (isnan(wS)) { float kph = wFindNum(sub, "wind_kph"); if (isnan(kph)) kph = wFindNum(sub, "windspeedKmph"); if (!isnan(kph)) wS = kph / 3.6f; }
    float wD = wFindNum(sub, "wind_direction_10m"); if (isnan(wD)) wD = wFindNum(sub, "wind_degree"); if (isnan(wD)) wD = wFindNum(sub, "winddirDegree");
    float wC = wFindNum(sub, "weather_code");
    if (!isnan(t)) {
      ws.temp = t; ws.hum = h; ws.press = p; ws.windSpd = wS;
      ws.windDir = isnan(wD) ? -1 : (int)wD; ws.wCode = isnan(wC) ? 1 : (int)wC; ws.ok = true;
    }
  } else {
    addSysLog("WEATHER", String(ws.city) + " HTTP=" + String(code) + " (" + url.substring(0, 64) + ")");
  }

  http.end();

}

void fetchInternetWeather() {
  if (WiFi.status() != WL_CONNECTED) return;
  ensureDefaultWeatherSrc();
  state.ledTempFlashUntil = millis() + 80UL;
  for (size_t i = 0; i < state.weatherSrc.size(); i++) {
    fetchSingleWeatherSlot(state.weatherSrc[i]);
    if (i == 0 && state.weatherSrc[0].ok) {
      state.netTemp = state.weatherSrc[0].temp; state.netHum = state.weatherSrc[0].hum;
      state.netPress = state.weatherSrc[0].press; state.netWeatherCode = state.weatherSrc[0].wCode;
      state.netWindSpeed = state.weatherSrc[0].windSpd; state.netWindDir = state.weatherSrc[0].windDir;
      state.weatherOk = true;
    }
  }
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
