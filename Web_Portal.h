#ifndef WEB_PORTAL_H
#define WEB_PORTAL_H

#include "Config.h"
#include "Sensors_NTP.h"
#include "LoRa_Weather.h"
#include "Display_UI.h"
#include <WebServer.h>

WebServer server(80);

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>MeshNode V4 Hub</title>
<style>
  body { font-family: sans-serif; background: #121212; color: #e0e0e0; margin: 0; padding: 10px; }
  .tabs { display: flex; flex-wrap: wrap; gap: 5px; margin-bottom: 12px; }
  .tab-btn { background: #252525; color: #bbb; border: 1px solid #333; padding: 8px 12px; cursor: pointer; border-radius: 6px; font-size: 13px; }
  .tab-btn.active { background: #007acc; color: #fff; border-color: #007acc; }
  .tab-content { display: none; background: #1e1e1e; padding: 14px; border-radius: 8px; border: 1px solid #2c2c2c; }
  .tab-content.active { display: block; }
  h3 { margin-top: 0; color: #4fc3f7; border-bottom: 1px solid #333; padding-bottom: 6px; font-size: 16px; }
  .row { margin-bottom: 10px; display: flex; flex-direction: column; }
  .row-inline { display: flex; align-items: center; gap: 8px; margin-bottom: 10px; flex-wrap: wrap; }
  label { font-size: 12px; color: #aaa; margin-bottom: 3px; }
  input[type="text"], input[type="password"], input[type="number"], select {
    background: #2a2a2a; color: #fff; border: 1px solid #444; padding: 7px; border-radius: 4px; font-size: 14px;
  }
  button { background: #007acc; color: #fff; border: none; padding: 9px 14px; border-radius: 5px; cursor: pointer; font-size: 13px; }
  button:hover { background: #005f9e; }
  button.sec { background: #383838; }
  button.danger { background: #b71c1c; }
  .card { background: #252525; padding: 10px; border-radius: 6px; margin-bottom: 10px; border: 1px solid #333; }
  .grid2 { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
  .chat-box { height: 180px; overflow-y: auto; background: #141414; padding: 8px; border-radius: 5px; border: 1px solid #333; margin-bottom: 8px; font-size: 13px; }
  .badge { background: #2e7d32; padding: 2px 6px; border-radius: 4px; font-size: 11px; }
</style>
</head>
<body>

<div class="tabs">
  <button class="tab-btn active" onclick="openTab(event, 'tab-dash')">Сводка и Чат</button>
  <button class="tab-btn" onclick="openTab(event, 'tab-assist')">Ассистент / Будильник</button>
  <button class="tab-btn" onclick="openTab(event, 'tab-mesh')">Мешка и Модули</button>
  <button class="tab-btn" onclick="openTab(event, 'tab-ext')">Внешние датчики / Экраны</button>
  <button class="tab-btn" onclick="openTab(event, 'tab-net')">Сеть / NTP / ПК</button>
</div>

<!-- 1. СВОДКА И ЧАТ -->
<div id="tab-dash" class="tab-content active">
  <h3>Телеметрия и Время</h3>
  <div class="card" id="status-box">Загрузка...</div>

  <h3>Умный дом (Реле)</h3>
  <div class="row-inline">
    <button onclick="toggleRelay(1)" id="btn-r1">Реле 1</button>
    <button onclick="toggleRelay(2)" id="btn-r2">Реле 2</button>
    <button class="sec" onclick="nextSlide()">След. слайд экрана</button>
  </div>

  <h3>Чат (LoRa эфир и ИИ на ПК)</h3>
  <div class="chat-box" id="chat-box"></div>
  <div class="row-inline">
    <input type="text" id="chat-input" placeholder="Сообщение..." style="flex:1;">
    <button onclick="sendChat('lora')">В LoRa</button>
    <button class="sec" onclick="sendChat('ai')">Спросить ИИ</button>
  </div>
</div>

<!-- 2. АССИСТЕНТ / БУДИЛЬНИК / ТАЙМЕР -->
<div id="tab-assist" class="tab-content">
  <h3>Лицо маскота и Фраза</h3>
  <div class="row">
    <label>Эмоция глаз:</label>
    <select id="m_emo">
      <option value="0">0 - Авто / Живой взгляд</option>
      <option value="1">1 - Радость (^ ^)</option>
      <option value="2">2 - Спокойный (- -)</option>
      <option value="3">3 - Удивление (O O)</option>
      <option value="4">4 - Хитрый (&gt; &lt;)</option>
      <option value="5">5 - Сон (u u)</option>
    </select>
  </div>
  <div class="row">
    <label>Постоянная фраза под глазами:</label>
    <input type="text" id="m_phr">
  </div>

  <h3>Будильник и Таймер</h3>
  <div class="row-inline">
    <input type="checkbox" id="al_en"> <label for="al_en">Будильник ВКЛ</label>
    <input type="number" id="al_h" min="0" max="23" style="width:60px;"> :
    <input type="number" id="al_m" min="0" max="59" style="width:60px;">
  </div>
  <div class="row">
    <label>Фраза при срабатывании будильника:</label>
    <input type="text" id="al_txt">
  </div>
  <div class="row-inline">
    <label>Пин зуммера (0=выкл):</label>
    <input type="number" id="buz_pin" style="width:70px;">
    <button class="danger" onclick="stopAlarm()">Стоп сигнал</button>
  </div>
  <div class="row-inline">
    <label>Таймер (сек):</label>
    <input type="number" id="tmr_sec" value="60" style="width:80px;">
    <button onclick="startTimer()">Старт таймера</button>
  </div>
  <button onclick="saveAll()">Сохранить настройки</button>
</div>

<!-- 3. МЕШКА И МОДУЛИ (GPS, ДАТЧИКИ, LORA) -->
<div id="tab-mesh" class="tab-content">
  <h3>Модуль GPS и Координаты</h3>
  <div class="row-inline">
    <input type="checkbox" id="gps_en"> <label for="gps_en">GPS Модуль ВКЛ</label>
    <label>Пин питания (0=выкл):</label>
    <input type="number" id="gps_pwr" style="width:65px;">
  </div>
  <div class="grid2">
    <div class="row"><label>GPS RX пин:</label><input type="number" id="gps_rx"></div>
    <div class="row"><label>GPS TX пин:</label><input type="number" id="gps_tx"></div>
  </div>
  <div class="row">
    <label>Источник координат:</label>
    <select id="c_src">
      <option value="0">0 - Спутники GPS</option>
      <option value="1">1 - Из браузера телефона</option>
      <option value="2">2 - Фиксированные вручную</option>
    </select>
  </div>
  <div class="grid2">
    <div class="row"><label>Широта (Lat):</label><input type="text" id="f_lat"></div>
    <div class="row"><label>Долгота (Lon):</label><input type="text" id="f_lon"></div>
  </div>
  <div class="row-inline">
    <button class="sec" onclick="getPhoneGps()">Взять координаты из сотика</button>
  </div>

  <h3>Метеодатчики (I2C)</h3>
  <div class="row-inline">
    <input type="checkbox" id="bme_en"> <label for="bme_en">BME280</label>
    <input type="checkbox" id="aht_en"> <label for="aht_en">AHT10</label>
  </div>
  <div class="grid2">
    <div class="row"><label>SDA пин:</label><input type="number" id="s_sda"></div>
    <div class="row"><label>SCL пин:</label><input type="number" id="s_scl"></div>
  </div>

  <h3>Радиомодуль LoRa (SX1262)</h3>
  <div class="row-inline">
    <input type="checkbox" id="lora_en"> <label for="lora_en">LoRa ВКЛ</label>
    <label>Имя узла:</label><input type="text" id="n_name" maxlength="6" style="width:80px;">
  </div>
  <div class="row">
    <label>Частота (МГц):</label>
    <input type="text" id="lora_frq">
  </div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>

<!-- 4. ВНЕШНИЕ ДАТЧИКИ / ЭКРАНЫ -->
<div id="tab-ext" class="tab-content">
  <h3>Карусель экранов</h3>
  <div class="row-inline">
    <input type="checkbox" id="sc_face"> <label for="sc_face">Лицо</label>
    <input type="checkbox" id="sc_ntp"> <label for="sc_ntp">NTP-часы</label>
    <input type="checkbox" id="sc_chat"> <label for="sc_chat">Чат</label>
  </div>
  <div class="row">
    <label>Время слайда в сек (0 = рандом от 3 до 15 сек):</label>
    <input type="number" id="car_sec">
  </div>

  <h3>Внешние узлы LoRa (выбор для метео-экранов)</h3>
  <div id="lora-nodes-list" class="card">Поиск узлов в эфире...</div>

  <h3>Внешний дисплей / Видео-мост</h3>
  <div class="grid2">
    <div class="row">
      <label>Шина дисплея:</label>
      <select id="ed_bus">
        <option value="0">0 - Отключен</option>
        <option value="1">1 - I2C</option>
        <option value="2">2 - SPI</option>
        <option value="3">3 - UART-Bridge (JSON 3.5"-50" ТВ)</option>
      </select>
    </div>
    <div class="row">
      <label>Чип контроллера:</label>
      <select id="ed_chip">
        <option value="0">0 - SSD1306 (OLED)</option>
        <option value="1">1 - SH1106 (OLED)</option>
        <option value="2">2 - ST7789 (TFT)</option>
        <option value="3">3 - ST7735 (TFT)</option>
        <option value="4">4 - Другой / Bridge</option>
      </select>
    </div>
  </div>
  <div class="grid2">
    <div class="row"><label>Ширина (px):</label><input type="number" id="ed_w"></div>
    <div class="row"><label>Высота (px):</label><input type="number" id="ed_h"></div>
    <div class="row"><label>SDA / MOSI / TX:</label><input type="number" id="ed_mosi"></div>
    <div class="row"><label>SCL / SCLK / RX:</label><input type="number" id="ed_sclk"></div>
    <div class="row"><label>CS пин:</label><input type="number" id="ed_cs"></div>
    <div class="row"><label>DC пин:</label><input type="number" id="ed_dc"></div>
    <div class="row"><label>RST пин:</label><input type="number" id="ed_rst"></div>
    <div class="row"><label>BL подсветка:</label><input type="number" id="ed_bl"></div>
  </div>
  <div class="row-inline">
    <input type="checkbox" id="io_en"> <label for="io_en">Встроенный OLED</label>
    <input type="checkbox" id="io_mir"> <label for="io_mir">Дублировать внешний экран</label>
  </div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>

<!-- 5. СЕТЬ / NTP / ПК (KOBOLDCPP) -->
<div id="tab-net" class="tab-content">
  <h3>Wi-Fi и Единицы измерения</h3>
  <div class="grid2">
    <div class="row"><label>Wi-Fi SSID:</label><input type="text" id="w_ssid"></div>
    <div class="row"><label>Wi-Fi Пароль:</label><input type="password" id="w_pass"></div>
    <div class="row"><label>NTP Пул:</label><input type="text" id="ntp_pool"></div>
    <div class="row"><label>Часовой пояс (сек):</label><input type="number" id="gmt_off"></div>
  </div>
  <div class="row-inline">
    <input type="checkbox" id="imp_u"> <label for="imp_u">Имперские единицы (°F, inHg, ft)</label>
  </div>

  <h3>Шлюз ИИ на ПК (KoboldCpp / Голос) и Реле</h3>
  <div class="row-inline">
    <input type="checkbox" id="ai_en"> <label for="ai_en">Связь с ПК ВКЛ</label>
    <input type="checkbox" id="fw_voice"> <label for="fw_voice">Озвучивать LoRa на ПК</label>
  </div>
  <div class="grid2">
    <div class="row"><label>IP адрес ПК:</label><input type="text" id="pc_ip"></div>
    <div class="row"><label>Порт KoboldCpp:</label><input type="number" id="kb_port"></div>
    <div class="row"><label>Порт моста голоса:</label><input type="number" id="br_port"></div>
  </div>
  <div class="grid2">
    <div class="row"><label>Пин Реле 1:</label><input type="number" id="r1_pin"></div>
    <div class="row"><label>Имя Реле 1:</label><input type="text" id="r1_name"></div>
    <div class="row"><label>Пин Реле 2:</label><input type="number" id="r2_pin"></div>
    <div class="row"><label>Имя Реле 2:</label><input type="text" id="r2_name"></div>
  </div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>

<script>
function openTab(evt, id) {
  document.querySelectorAll('.tab-content').forEach(el => el.classList.remove('active'));
  document.querySelectorAll('.tab-btn').forEach(el => el.classList.remove('active'));
  document.getElementById(id).classList.add('active');
  evt.currentTarget.classList.add('active');
}

function loadSettings() {
  fetch('/api/config').then(r => r.json()).then(d => {
    for (let k in d) {
      let el = document.getElementById(k);
      if (!el) continue;
      if (el.type === 'checkbox') el.checked = d[k];
      else el.value = d[k];
    }
  });
}

function saveAll() {
  let data = {};
  document.querySelectorAll('input, select').forEach(el => {
    if (!el.id || el.id === 'chat-input' || el.id === 'tmr_sec') return;
    data[el.id] = (el.type === 'checkbox') ? el.checked : el.value;
  });
  fetch('/api/config', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify(data)
  }).then(() => alert('Сохранено! Перезагрузка...'));
}

function updateLive() {
  fetch('/api/state').then(r => r.json()).then(s => {
    document.getElementById('status-box').innerHTML =
      `<b>IP:</b> ${s.ip} | <b>GPS:</b> ${s.t_gps} (Спутн: ${s.sats}, ±${s.acc})<br>` +
      `<b>NET:</b> ${s.t_net} | <b>Глаза:</b> ${s.eye}<br>` +
      `<b>Дом:</b> ${s.in_t} / ${s.in_h}% / ${s.in_p}<br>` +
      `<b>Улица:</b> ${s.out_t} / ${s.out_h}% / ${s.out_p}<br>` +
      `<b>LoRa RX/TX:</b> ${s.rx} / ${s.tx}`;

    document.getElementById('btn-r1').innerText = `${s.r1_name}: ${s.r1 ? 'ВКЛ' : 'ВЫКЛ'}`;
    document.getElementById('btn-r2').innerText = `${s.r2_name}: ${s.r2 ? 'ВКЛ' : 'ВЫКЛ'}`;

    let cb = document.getElementById('chat-box');
    cb.innerHTML = s.chat.map(m => `<div><span class="badge">${m.t}</span> <b>${m.s}:</b> ${m.txt}</div>`).join('');

    let nl = document.getElementById('lora-nodes-list');
    if (s.nodes.length === 0) {
      nl.innerHTML = 'Соседние узлы LoRa пока не обнаружены';
    } else {
      nl.innerHTML = s.nodes.map(n =>
        `<div class="row-inline"><input type="checkbox" ${n.sel ? 'checked' : ''} onchange="toggleNode('${n.id}', this.checked)">` +
        `<b>${n.name}</b> (${n.id}) | ${n.t} | RSSI: ${n.rssi}</div>`
      ).join('');
    }
  });
}

function toggleNode(id, sel) {
  fetch(`/api/node_sel?id=${encodeURIComponent(id)}&sel=${sel ? 1 : 0}`);
}

function toggleRelay(n) { fetch(`/api/relay?n=${n}`).then(updateLive); }
function nextSlide() { fetch('/api/next_slide'); }
function stopAlarm() { fetch('/api/stop_alarm'); }
function startTimer() {
  let sec = document.getElementById('tmr_sec').value;
  fetch(`/api/timer?sec=${sec}`);
}

function sendChat(target) {
  let inp = document.getElementById('chat-input');
  if (!inp.value.trim()) return;
  fetch(`/api/chat?target=${target}&msg=${encodeURIComponent(inp.value)}`).then(() => {
    inp.value = '';
    updateLive();
  });
}

function getPhoneGps() {
  if (!navigator.geolocation) return alert('Геолокация не поддерживается');
  navigator.geolocation.getCurrentPosition(pos => {
    document.getElementById('f_lat').value = pos.coords.latitude.toFixed(6);
    document.getElementById('f_lon').value = pos.coords.longitude.toFixed(6);
    document.getElementById('c_src').value = '1';
    alert('Координаты получены! Нажмите Сохранить.');
  }, err => alert('Ошибка GPS: ' + err.message));
}

loadSettings();
setInterval(updateLive, 2500);
updateLive();
</script>
</body>
</html>
)rawliteral";

// Вспомогательные парсеры JSON из тела POST запроса
String getJsonStr(const String& body, const String& key) {
  String search = "\"" + key + "\":";
  int idx = body.indexOf(search);
  if (idx < 0) return "";
  int start = idx + search.length();
  if (body.charAt(start) == '"') {
    int end = body.indexOf('"', start + 1);
    return (end > start) ? body.substring(start + 1, end) : "";
  } else {
    int end = body.indexOf(',', start);
    if (end < 0) end = body.indexOf('}', start);
    return (end > start) ? body.substring(start, end) : "";
  }
}

bool getJsonBool(const String& body, const String& key) {
  String v = getJsonStr(body, key);
  return (v == "true" || v == "1");
}

void initWebServer() {
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_HTML);
  });

  server.on("/api/config", HTTP_GET, []() {
    String j = "{";
    j += "\"w_ssid\":\"" + String(cfg.wifiSsid) + "\",";
    j += "\"w_pass\":\"" + String(cfg.wifiPass) + "\",";
    j += "\"ntp_pool\":\"" + String(cfg.ntpPool) + "\",";
    j += "\"gmt_off\":" + String(cfg.gmtOffsetSec) + ",";
    j += "\"imp_u\":" + String(cfg.imperialUnits ? "true" : "false") + ",";
    j += "\"m_emo\":" + String(cfg.mascotEmotion) + ",";
    j += "\"m_phr\":\"" + String(cfg.mascotPhrase) + "\",";
    j += "\"buz_pin\":" + String(cfg.buzzerPin) + ",";
    j += "\"al_en\":" + String(cfg.alarmEnabled ? "true" : "false") + ",";
    j += "\"al_h\":" + String(cfg.alarmHour) + ",";
    j += "\"al_m\":" + String(cfg.alarmMin) + ",";
    j += "\"al_txt\":\"" + String(cfg.alarmText) + "\",";
    j += "\"ai_en\":" + String(cfg.aiGatewayEnabled ? "true" : "false") + ",";
    j += "\"pc_ip\":\"" + String(cfg.pcHostIp) + "\",";
    j += "\"kb_port\":" + String(cfg.koboldPort) + ",";
    j += "\"br_port\":" + String(cfg.bridgePort) + ",";
    j += "\"fw_voice\":" + String(cfg.forwardLoraToVoice ? "true" : "false") + ",";
    j += "\"r1_pin\":" + String(cfg.relay1Pin) + ",";
    j += "\"r1_name\":\"" + String(cfg.relay1Name) + "\",";
    j += "\"r2_pin\":" + String(cfg.relay2Pin) + ",";
    j += "\"r2_name\":\"" + String(cfg.relay2Name) + "\",";
    j += "\"gps_en\":" + String(cfg.gpsEnabled ? "true" : "false") + ",";
    j += "\"gps_pwr\":" + String(cfg.gpsPwrPin) + ",";
    j += "\"gps_rx\":" + String(cfg.gpsRxPin) + ",";
    j += "\"gps_tx\":" + String(cfg.gpsTxPin) + ",";
    j += "\"c_src\":" + String(cfg.coordSource) + ",";
    j += "\"f_lat\":" + String(cfg.fixedLat, 6) + ",";
    j += "\"f_lon\":" + String(cfg.fixedLon, 6) + ",";
    j += "\"bme_en\":" + String(cfg.bme280Enabled ? "true" : "false") + ",";
    j += "\"aht_en\":" + String(cfg.aht10Enabled ? "true" : "false") + ",";
    j += "\"s_sda\":" + String(cfg.sensorSdaPin) + ",";
    j += "\"s_scl\":" + String(cfg.sensorSclPin) + ",";
    j += "\"lora_en\":" + String(cfg.loraEnabled ? "true" : "false") + ",";
    j += "\"lora_frq\":" + String(cfg.loraFreq, 3) + ",";
    j += "\"n_name\":\"" + String(cfg.nodeShortName) + "\",";
    j += "\"io_en\":" + String(cfg.internalOledEnabled ? "true" : "false") + ",";
    j += "\"io_mir\":" + String(cfg.internalOledMirror ? "true" : "false") + ",";
    j += "\"ed_bus\":" + String(cfg.extDispBus) + ",";
    j += "\"ed_chip\":" + String(cfg.extDispChip) + ",";
    j += "\"ed_w\":" + String(cfg.extDispW) + ",";
    j += "\"ed_h\":" + String(cfg.extDispH) + ",";
    j += "\"ed_mosi\":" + String(cfg.extDispSdaMosi) + ",";
    j += "\"ed_sclk\":" + String(cfg.extDispSclSclk) + ",";
    j += "\"ed_cs\":" + String(cfg.extDispCs) + ",";
    j += "\"ed_dc\":" + String(cfg.extDispDc) + ",";
    j += "\"ed_rst\":" + String(cfg.extDispRst) + ",";
    j += "\"ed_bl\":" + String(cfg.extDispBl) + ",";
    j += "\"car_sec\":" + String(cfg.carouselSec) + ",";
    j += "\"sc_face\":" + String(cfg.faceScreenEnabled ? "true" : "false") + ",";
    j += "\"sc_ntp\":" + String(cfg.ntpScreenEnabled ? "true" : "false") + ",";
    j += "\"sc_chat\":" + String(cfg.chatScreenEnabled ? "true" : "false");
    j += "}";
    server.send(200, "application/json", j);
  });

  server.on("/api/config", HTTP_POST, []() {
    String b = server.arg("plain");
    strlcpy(cfg.wifiSsid, getJsonStr(b, "w_ssid").c_str(), sizeof(cfg.wifiSsid));
    strlcpy(cfg.wifiPass, getJsonStr(b, "w_pass").c_str(), sizeof(cfg.wifiPass));
    strlcpy(cfg.ntpPool, getJsonStr(b, "ntp_pool").c_str(), sizeof(cfg.ntpPool));
    cfg.gmtOffsetSec  = getJsonStr(b, "gmt_off").toInt();
    cfg.imperialUnits = getJsonBool(b, "imp_u");

    cfg.mascotEmotion = getJsonStr(b, "m_emo").toInt();
    strlcpy(cfg.mascotPhrase, getJsonStr(b, "m_phr").c_str(), sizeof(cfg.mascotPhrase));
    cfg.buzzerPin     = getJsonStr(b, "buz_pin").toInt();
    cfg.alarmEnabled  = getJsonBool(b, "al_en");
    cfg.alarmHour     = getJsonStr(b, "al_h").toInt();
    cfg.alarmMin      = getJsonStr(b, "al_m").toInt();
    strlcpy(cfg.alarmText, getJsonStr(b, "al_txt").c_str(), sizeof(cfg.alarmText));

    cfg.aiGatewayEnabled   = getJsonBool(b, "ai_en");
    strlcpy(cfg.pcHostIp, getJsonStr(b, "pc_ip").c_str(), sizeof(cfg.pcHostIp));
    cfg.koboldPort         = getJsonStr(b, "kb_port").toInt();
    cfg.bridgePort         = getJsonStr(b, "br_port").toInt();
    cfg.forwardLoraToVoice = getJsonBool(b, "fw_voice");

    cfg.relay1Pin = getJsonStr(b, "r1_pin").toInt();
    strlcpy(cfg.relay1Name, getJsonStr(b, "r1_name").c_str(), sizeof(cfg.relay1Name));
    cfg.relay2Pin = getJsonStr(b, "r2_pin").toInt();
    strlcpy(cfg.relay2Name, getJsonStr(b, "r2_name").c_str(), sizeof(cfg.relay2Name));

    cfg.gpsEnabled  = getJsonBool(b, "gps_en");
    cfg.gpsPwrPin   = getJsonStr(b, "gps_pwr").toInt();
    cfg.gpsRxPin    = getJsonStr(b, "gps_rx").toInt();
    cfg.gpsTxPin    = getJsonStr(b, "gps_tx").toInt();
    cfg.coordSource = getJsonStr(b, "c_src").toInt();
    cfg.fixedLat    = getJsonStr(b, "f_lat").toDouble();
    cfg.fixedLon    = getJsonStr(b, "f_lon").toDouble();

    cfg.bme280Enabled = getJsonBool(b, "bme_en");
    cfg.aht10Enabled  = getJsonBool(b, "aht_en");
    cfg.sensorSdaPin  = getJsonStr(b, "s_sda").toInt();
    cfg.sensorSclPin  = getJsonStr(b, "s_scl").toInt();

    cfg.loraEnabled = getJsonBool(b, "lora_en");
    cfg.loraFreq    = getJsonStr(b, "lora_frq").toFloat();
    strlcpy(cfg.nodeShortName, getJsonStr(b, "n_name").c_str(), sizeof(cfg.nodeShortName));

    cfg.internalOledEnabled = getJsonBool(b, "io_en");
    cfg.internalOledMirror  = getJsonBool(b, "io_mir");
    cfg.extDispBus     = getJsonStr(b, "ed_bus").toInt();
    cfg.extDispChip    = getJsonStr(b, "ed_chip").toInt();
    cfg.extDispW       = getJsonStr(b, "ed_w").toInt();
    cfg.extDispH       = getJsonStr(b, "ed_h").toInt();
    cfg.extDispSdaMosi = getJsonStr(b, "ed_mosi").toInt();
    cfg.extDispSclSclk = getJsonStr(b, "ed_sclk").toInt();
    cfg.extDispCs      = getJsonStr(b, "ed_cs").toInt();
    cfg.extDispDc      = getJsonStr(b, "ed_dc").toInt();
    cfg.extDispRst     = getJsonStr(b, "ed_rst").toInt();
    cfg.extDispBl      = getJsonStr(b, "ed_bl").toInt();

    cfg.carouselSec       = getJsonStr(b, "car_sec").toInt();
    cfg.faceScreenEnabled = getJsonBool(b, "sc_face");
    cfg.ntpScreenEnabled  = getJsonBool(b, "sc_ntp");
    cfg.chatScreenEnabled = getJsonBool(b, "sc_chat");

    saveConfig();
    server.send(200, "text/plain", "OK");
    delay(400);
    ESP.restart();
  });

  server.on("/api/state", HTTP_GET, []() {
    String j = "{";
    j += "\"ip\":\"" + state.ipAddress + "\",";
    j += "\"t_gps\":\"" + formatTimeHMS(getCurrentGpsUtc(), true) + "\",";
    j += "\"t_net\":\"" + formatTimeHMS(getCurrentNetUtc(), true) + "\",";
    j += "\"sats\":" + String(state.gpsSats) + ",";
    j += "\"acc\":\"" + fmtDist(state.accuracyMeters) + "\",";
    j += "\"eye\":\"" + state.ntpEyeStr + "\",";
    j += "\"in_t\":\"" + fmtTemp(state.homeTemp) + "\",";
    j += "\"in_h\":\"" + (isnan(state.homeHum) ? "--" : String(state.homeHum, 0)) + "\",";
    j += "\"in_p\":\"" + fmtPress(state.homePress) + "\",";
    j += "\"out_t\":\"" + fmtTemp(state.netTemp) + "\",";
    j += "\"out_h\":\"" + (isnan(state.netHum) ? "--" : String(state.netHum, 0)) + "\",";
    j += "\"out_p\":\"" + fmtPress(state.netPress) + "\",";
    j += "\"rx\":" + String(state.loraRxCount) + ",";
    j += "\"tx\":" + String(state.loraTxCount) + ",";
    j += "\"r1\":" + String(state.relay1State ? "true" : "false") + ",";
    j += "\"r1_name\":\"" + String(cfg.relay1Name) + "\",";
    j += "\"r2\":" + String(state.relay2State ? "true" : "false") + ",";
    j += "\"r2_name\":\"" + String(cfg.relay2Name) + "\",";

    j += "\"chat\":[";
    for (size_t i = 0; i < state.chatHistory.size(); i++) {
      if (i > 0) j += ",";
      String txt = state.chatHistory[i].text;
      txt.replace("\"", "'");
      j += "{\"t\":\"" + state.chatHistory[i].timeStr + "\",\"s\":\"" + state.chatHistory[i].sender + "\",\"txt\":\"" + txt + "\"}";
    }
    j += "],\"nodes\":[";
    for (size_t i = 0; i < state.loraNodes.size(); i++) {
      if (i > 0) j += ",";
      LoraNodeData &nd = state.loraNodes[i];
      j += "{\"id\":\"" + nd.id + "\",\"name\":\"" + nd.shortName + "\",\"t\":\"" + fmtTemp(nd.temp) + "\",\"rssi\":" + String(nd.rssi) + ",\"sel\":" + String(nd.selectedForScreen ? "true" : "false") + "}";
    }
    j += "]}";
    server.send(200, "application/json", j);
  });

  // Внешнее API для ПК (Джарвис может менять фразу, эмоцию, реле и слать ответы в чат)
  server.on("/api/face", HTTP_GET, []() {
    if (server.hasArg("emo")) cfg.mascotEmotion = server.arg("emo").toInt();
    if (server.hasArg("phrase")) state.facePhraseRuntime = server.arg("phrase");
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/relay", HTTP_GET, []() {
    int n = server.arg("n").toInt();
    if (n == 1) setRelayState(1, server.hasArg("val") ? (server.arg("val") == "1") : !state.relay1State);
    if (n == 2) setRelayState(2, server.hasArg("val") ? (server.arg("val") == "1") : !state.relay2State);
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/node_sel", HTTP_GET, []() {
    String id = server.arg("id");
    bool sel = (server.arg("sel") == "1");
    for (size_t i = 0; i < state.loraNodes.size(); i++) {
      if (state.loraNodes[i].id == id) {
        state.loraNodes[i].selectedForScreen = sel;
        break;
      }
    }
    syncSavedLoraIds();
    saveConfig();
    rebuildCarousel();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/chat", HTTP_GET, []() {
    String target = server.arg("target");
    String msg = server.arg("msg");
    if (target == "lora") {
      sendLoraTextMessage(msg);
    } else if (target == "ai") {
      addChatMessage("ВЫ", msg, false);
      String ans = askKoboldAi(msg);
      addChatMessage("AI", ans, false);
      state.facePhraseRuntime = ans;
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/next_slide", HTTP_GET, []() {
    nextCarouselSlide();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/stop_alarm", HTTP_GET, []() {
    state.alarmRinging = false;
    state.timerRinging = false;
    state.facePhraseRuntime = "";
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/timer", HTTP_GET, []() {
    uint32_t sec = server.arg("sec").toInt();
    if (sec > 0) {
      state.timerRemainingSec = sec;
      state.timerRunning = true;
      state.timerRinging = false;
    }
    server.send(200, "text/plain", "OK");
  });

  server.begin();
}

void handleWebServer() {
  server.handleClient();
}

#endif
