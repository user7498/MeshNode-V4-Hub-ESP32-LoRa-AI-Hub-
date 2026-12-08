#ifndef WEB_PORTAL_H
#define WEB_PORTAL_H

#include <Arduino.h>
#include <WebServer.h>
#include "Config.h"
#include "Sensors.h"
#include "NTP_Clock.h"
#include "AI_Bridge.h"
#include "LoRa_Mesh.h"
#include "Display_UI.h"

WebServer server(80);

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Mesh + AI + NTP Hub</title>
<style>
  body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; background: #0f172a; color: #e2e8f0; margin: 0; padding: 12px; }
  h2 { margin: 0 0 10px 0; color: #38bdf8; font-size: 20px; }
  .tabs { display: flex; flex-wrap: wrap; gap: 6px; margin-bottom: 12px; }
  .tab { background: #1e293b; border: 1px solid #334155; color: #cbd5e1; padding: 8px 12px; border-radius: 6px; cursor: pointer; font-size: 13px; }
  .tab.active { background: #0284c7; color: #fff; border-color: #38bdf8; font-weight: 600; }
  .panel { display: none; background: #1e293b; border: 1px solid #334155; border-radius: 8px; padding: 14px; }
  .panel.active { display: block; }
  .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(220px, 1fr)); gap: 10px; }
  .card { background: #0f172a; border: 1px solid #334155; border-radius: 6px; padding: 10px; }
  .card h4 { margin: 0 0 8px 0; color: #7dd3fc; font-size: 14px; border-bottom: 1px solid #1e293b; padding-bottom: 4px; }
  label { display: block; font-size: 12px; color: #94a3b8; margin-top: 6px; }
  input, select { width: 100%; box-sizing: border-box; background: #1e293b; border: 1px solid #475569; color: #f8fafc; padding: 6px 8px; border-radius: 4px; margin-top: 2px; font-size: 13px; }
  input[type="checkbox"] { width: auto; margin-right: 6px; }
  .chk { display: flex; align-items: center; margin-top: 8px; font-size: 13px; color: #e2e8f0; cursor: pointer; }
  button { background: #0284c7; color: #fff; border: none; padding: 8px 14px; border-radius: 5px; cursor: pointer; font-size: 13px; font-weight: 600; margin-top: 8px; }
  button:hover { background: #0369a1; }
  button.sec { background: #334155; }
  button.warn { background: #d97706; }
  button.ok { background: #059669; }
  .chat-box { height: 180px; overflow-y: auto; background: #0f172a; border: 1px solid #334155; padding: 8px; border-radius: 5px; font-size: 13px; margin-bottom: 8px; }
  .msg { margin-bottom: 5px; }
  .msg b { color: #38bdf8; }
  table { width: 100%; border-collapse: collapse; font-size: 12px; margin-top: 6px; }
  th, td { border-bottom: 1px solid #334155; padding: 6px 4px; text-align: left; }
  .stat-val { font-size: 18px; font-weight: 700; color: #f8fafc; }
</style>
</head>
<body>

<h2>Mesh + NTP + AI Station</h2>

<div class="tabs">
  <button class="tab active" onclick="showTab(0)">Обзор и Чат</button>
  <button class="tab" onclick="showTab(1)">Мешка / MQTT / Датчики</button>
  <button class="tab" onclick="showTab(2)">Экраны и Яркость</button>
  <button class="tab" onclick="showTab(3)">Ассистент и Сеть</button>
</div>

<div class="panel active" id="p0">
  <div class="grid">
    <div class="card">
      <h4>Время и Спутники</h4>
      <div>GPS: <span class="stat-val" id="st_gps_t">--:--:--</span></div>
      <div>NET: <span class="stat-val" id="st_net_t">--:--:--</span></div>
      <div style="font-size:12px;color:#94a3b8;margin-top:4px;">Спутники: <b id="st_sats">0</b> | Точность: <b id="st_acc">--</b></div>
    </div>
    <div class="card">
      <h4>Погода (Дом / Улица)</h4>
      <div>Дом: <span class="stat-val" id="st_in">--</span></div>
      <div>Улица: <span class="stat-val" id="st_out">--</span></div>
      <div style="font-size:12px;color:#94a3b8;margin-top:4px;">IP: <b id="st_ip">0.0.0.0</b> | MQTT: <b id="st_mq">OFF</b></div>
    </div>
    <div class="card">
      <h4>Быстрые действия</h4>
      <button class="ok" onclick="apiCmd('/api/scan_nodes')">Поиск нод (LoRa + MQTT)</button>
      <button class="sec" onclick="apiCmd('/api/next_slide')">Следующий слайд</button>
      <button class="warn" onclick="apiCmd('/api/wake_ai')">Джарвис: Слушаю (О_о)</button>
      <div style="margin-top:6px;">
        <button class="sec" id="btn_r1" onclick="apiCmd('/api/relay?id=1')">Реле 1: OFF</button>
        <button class="sec" id="btn_r2" onclick="apiCmd('/api/relay?id=2')">Реле 2: OFF</button>
      </div>
    </div>
  </div>
  <div class="card" style="margin-top:10px;">
    <h4>Чат (LoRa / MQTT / KoboldCpp ИИ)</h4>
    <div class="chat-box" id="chat_box"></div>
    <div style="display:flex;gap:6px;">
      <select id="chat_to" style="width:165px;">
      <option value="broadcast">Общий канал</option>
      </select>
      <input type="text" id="chat_in" placeholder="Сообщение в эфир или вопрос ИИ...">

      <button onclick="sendChat('lora')">В Эфир</button>
      <button class="ok" onclick="sendChat('ai')">Спросить ИИ</button>
    </div>
  </div>
</div>
<div class="panel" id="p1">
  <div class="grid">
    <div class="card">
      <h4>Модуль LoRa (SX1262)</h4>
      <label class="chk"><input type="checkbox" id="loraEnabled"> Включить LoRa радиомодуль</label>
      <label>Короткое имя узла (4 симв.)</label>
      <input type="text" maxlength="4" id="nodeShortName">
      <label>Частота (МГц)</label>
      <input type="number" step="0.001" id="loraFreq">
      <label>Пресет модема</label>
      <select id="loraModemPreset">
        <option value="0">LongFast (SF11 / BW250 — стандарт)</option>
        <option value="1">LongSlow (SF12 / BW125 — макс. дальность)</option>
        <option value="2">LongModerate (SF11 / BW125)</option>
        <option value="3">MediumFast (SF9 / BW250)</option>
        <option value="4">ShortFast (SF7 / BW250 — быстрый)</option>
      </select>
      <label>Роль в сети</label>
      <select id="loraRole">
        <option value="0">CLIENT (Приём + ретрансляция)</option>
        <option value="1">CLIENT_MUTE (Только приём/свои пакеты)</option>
        <option value="2">ROUTER (Приоритет ретрансляции)</option>
        <option value="3">TRACKER (Частый маяк телеметрии)</option>
      </select>
    </div>

    <div class="card">
      <h4>Транспорт MQTT (Одновременно с LoRa)</h4>
      <label class="chk"><input type="checkbox" id="mqttEnabled"> Включить MQTT клиент</label>
      <label class="chk"><input type="checkbox" id="mqttBridgeLora"> Мост LoRa ↔ MQTT (обмен пакетами)</label>
      <label>Сервер MQTT</label>
      <input type="text" id="mqttServer">
      <label>Порт</label>
      <input type="number" id="mqttPort">
      <label>Пользователь / Пароль</label>
      <div style="display:flex;gap:4px;">
        <input type="text" id="mqttUser" placeholder="User">
        <input type="text" id="mqttPass" placeholder="Pass">
      </div>
      <label>Топик подписки</label>
      <input type="text" id="mqttTopic">
    </div>

    <div class="card">
      <h4>Локальные метеодатчики (I2C)</h4>
      <label>Датчик давления / температуры</label>
      <select id="sensorBaroModel">
        <option value="0">Отключен</option>
        <option value="1">BME280 (Темп + Влажн + Давл)</option>
        <option value="2">BMP280 (Только Темп + Давл)</option>
      </select>
      <label>Датчик температуры / влажности</label>
      <select id="sensorHumModel">
        <option value="0">Отключен</option>
        <option value="1">AHT10</option>
        <option value="2">AHT20</option>
      </select>
      <label>Корректировка температуры (°C)</label>
      <input type="number" step="0.1" id="tempOffset">
      <label>Пины I2C (SDA / SCL)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="sensorSdaPin" placeholder="SDA (17)">
        <input type="number" id="sensorSclPin" placeholder="SCL (18)">
      </div>
    </div>

    <div class="card">
      <h4>Модуль GPS и Координаты</h4>
      <label class="chk"><input type="checkbox" id="gpsEnabled"> Включить GPS приёмник</label>
      <label>Пин питания GNSS (0 = выкл)</label>
      <input type="number" id="gpsPwrPin">
      <label>Пины UART (RX / TX)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="gpsRxPin" placeholder="RX (42)">
        <input type="number" id="gpsTxPin" placeholder="TX (41)">
      </div>
      <label>Источник координат</label>
      <select id="coordSource">
        <option value="0">Авто от спутников GPS</option>
        <option value="1">Из браузера телефона</option>
        <option value="2">Фиксированные вручную</option>
      </select>
      <div style="display:flex;gap:4px;margin-top:4px;">
        <input type="number" step="0.0001" id="fixedLat" placeholder="Широта">
        <input type="number" step="0.0001" id="fixedLon" placeholder="Долгота">
      </div>
      <button class="sec" type="button" onclick="getPhoneGeo()">Взять координаты из телефона</button>
    </div>
  </div>
    <div class="card" style="margin-top:10px;">
    <h4>Внешние ноды (LoRa и MQTT) <button class="ok" style="margin:0 0 0 8px;padding:4px 10px;" onclick="apiCmd('/api/scan_nodes')">Поиск нод</button></h4>
    <div style="display:flex;gap:6px;margin:6px 0;">
      <input type="text" id="man_id" placeholder="ID ноды (напр. !a1b2c374)">
      <input type="text" id="man_name" placeholder="Имя (4 симв.)" maxlength="4" style="width:110px;">
      <button class="sec" style="margin:0;" onclick="addNodeManual()">+ Добавить</button>
    </div>
    <table>
      <thead><tr><th>Слайд</th><th>Имя</th><th>ID</th><th>Канал</th><th>Темп / Влажн</th><th>RSSI</th></tr></thead>
      <tbody id="nodes_tbl"></tbody>
    </table>
  </div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>

<div class="panel" id="p2">
  <div class="grid">
    <div class="card">
      <h4>Встроенный OLED (внутри корпуса)</h4>
      <label class="chk"><input type="checkbox" id="internalOledEnabled"> Включить встроенный OLED</label>
      <label class="chk"><input type="checkbox" id="internalOledMirror"> Дублировать внешний экран</label>
      <label>Яркость OLED (0..255)</label>
      <input type="range" min="1" max="255" id="internalOledBrightness" oninput="setBrightLive()">
    </div>

    <div class="card">
      <h4>Внешний дисплей / Видео-мост</h4>
      <label>Шина подключения</label>
      <select id="extDispBus">
        <option value="0">0 - Отключен</option>
        <option value="1">1 - I2C (OLED)</option>
        <option value="2">2 - SPI (TFT / OLED)</option>
        <option value="3">3 - UART-Bridge (JSON для 3.5"-50" ТВ)</option>
      </select>
      <label>Чип дисплея</label>
      <select id="extDispChip">
        <option value="0">SSD1306 (Ч/Б OLED)</option>
        <option value="1">SH1106 (Ч/Б OLED 1.3")</option>
        <option value="2">ST7789 (Цветной TFT)</option>
        <option value="3">ST7735 (Цветной TFT 1.8")</option>
        <option value="4">Другой / Внешний контроллер</option>
      </select>
      <label>Разрешение (Ширина x Высота)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="extDispW" placeholder="240">
        <input type="number" id="extDispH" placeholder="240">
      </div>
      <label>Яркость внешнего экрана (0..255)</label>
      <input type="range" min="1" max="255" id="extDispBrightness" oninput="setBrightLive()">
      <label>Пины SPI/I2C (MOSI/SDA, SCLK/SCL, CS, DC, RST, BL)</label>
      <div style="display:grid;grid-template-columns:repeat(3,1fr);gap:4px;">
        <input type="number" id="extDispSdaMosi" title="MOSI/SDA">
        <input type="number" id="extDispSclSclk" title="SCLK/SCL">
        <input type="number" id="extDispCs" title="CS">
        <input type="number" id="extDispDc" title="DC">
        <input type="number" id="extDispRst" title="RST">
        <input type="number" id="extDispBl" title="BL">
      </div>
    </div>

    <div class="card">
      <h4>Карусель слайдов и Кнопка</h4>
      <label>Время показа слайда (0 = рандом 3..15 сек)</label>
      <input type="number" id="carouselSec">
      <label>Пин физической кнопки (0 = PRG, 255 = выкл)</label>
      <input type="number" id="btnPin">
      <label class="chk"><input type="checkbox" id="faceScreenEnabled"> Слайд 1: Лицо маскота + фраза (без часов)</label>
      <label class="chk"><input type="checkbox" id="clockScreenEnabled"> Слайд 2: Крупные часы + мелкая дата</label>
      <label class="chk"><input type="checkbox" id="ntpScreenEnabled"> Слайд 3: NTP-часы (GPS / NET + глаза)</label>
      <label class="chk"><input type="checkbox" id="chatScreenEnabled"> Слайд Чата / Уведомлений</label>
    </div>
  </div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>
<div class="panel" id="p3">
  <div class="grid">
    <div class="card">
      <h4>Лицо, Эмоции и Будильник</h4>
      <label>Режим глаз маскота</label>
      <select id="mascotEmotion">
        <option value="0">0 - Авто по времени суток (квадраты)</option>
        <option value="1">1 - День (полные квадраты)</option>
        <option value="2">2 - Утро/Вечер (пол-квадрата)</option>
        <option value="3">3 - Ночь (контурные квадраты)</option>
        <option value="4">4 - Прищур</option>
      </select>
      <label>Подпись / Фраза под глазами</label>
      <input type="text" id="mascotPhrase">
      <label class="chk"><input type="checkbox" id="alarmEnabled"> Включить будильник</label>
      <div style="display:flex;gap:4px;">
        <input type="number" min="0" max="23" id="alarmHour" placeholder="Час">
        <input type="number" min="0" max="59" id="alarmMin" placeholder="Мин">
      </div>
      <label>Текст будильника / Пин пищалки (0=выкл)</label>
      <div style="display:flex;gap:4px;">
        <input type="text" id="alarmText">
        <input type="number" id="buzzerPin" style="width:70px;">
      </div>
      <label>Таймер (секунды)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="tmr_sec" value="300">
        <button class="ok" style="margin:2px 0 0 0;" onclick="apiCmd('/api/timer?sec='+document.getElementById('tmr_sec').value)">Старт</button>
        <button class="sec" style="margin:2px 0 0 0;" onclick="apiCmd('/api/timer?sec=0')">Стоп</button>
      </div>
    </div>

    <div class="card">
      <h4>Шлюз ИИ (ПК / KoboldCpp) и Умный дом</h4>
      <label class="chk"><input type="checkbox" id="aiGatewayEnabled"> Включить связь с ПК</label>
      <label class="chk"><input type="checkbox" id="forwardLoraToVoice"> Озвучивать входящие LoRa на ПК</label>
      <label>IP компьютера с KoboldCpp</label>
      <input type="text" id="pcHostIp">
      <label>Порты (KoboldCpp / Голосовой мост)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="koboldPort">
        <input type="number" id="bridgePort">
      </div>
      <label>Реле 1 (Пин / Название)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="relay1Pin" style="width:70px;">
        <input type="text" id="relay1Name">
      </div>
      <label>Реле 2 (Пин / Название)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="relay2Pin" style="width:70px;">
        <input type="text" id="relay2Name">
      </div>
    </div>

        <div class="card">
      <h4>Сеть Wi-Fi, NTP и Единицы</h4>
      <label>Имя Wi-Fi (SSID)</label>
      <input type="text" id="wifiSsid">
      <label>Пароль Wi-Fi</label>
      <input type="password" id="wifiPass">
      <label>Пул времени NTP (Интернет)</label>
      <input type="text" id="ntpPool">
      <label>Часовой пояс (секунды, +5ч = 18000)</label>
      <input type="number" id="gmtOffsetSec">
      <label class="chk"><input type="checkbox" id="ntpServerEnabled"> Локальный NTP-сервер (UDP порт 123)</label>
      <label class="chk"><input type="checkbox" id="imperialUnits"> Имперская система (°F, inHg, ft)</label>
    </div>

  </div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>
<script>
const fields = [
  'wifiSsid','wifiPass','ntpPool','gmtOffsetSec','imperialUnits',
  'mascotEmotion','mascotPhrase','buzzerPin','alarmEnabled','alarmHour','alarmMin','alarmText',
  'aiGatewayEnabled','pcHostIp','koboldPort','bridgePort','forwardLoraToVoice',
  'relay1Pin','relay1Name','relay2Pin','relay2Name',
  'gpsEnabled','gpsPwrPin','gpsRxPin','gpsTxPin','coordSource','fixedLat','fixedLon',
  'sensorBaroModel','sensorHumModel','tempOffset','sensorSdaPin','sensorSclPin',
  'loraEnabled','loraFreq','loraModemPreset','loraRole','nodeShortName',
  'mqttEnabled','mqttServer','mqttPort','mqttUser','mqttPass','mqttTopic','mqttBridgeLora',
  'internalOledEnabled','internalOledMirror','internalOledBrightness',
  'extDispBus','extDispChip','extDispW','extDispH','extDispBrightness',
  'extDispSdaMosi','extDispSclSclk','extDispCs','extDispDc','extDispRst','extDispBl',
  'btnPin','carouselSec','faceScreenEnabled','clockScreenEnabled','ntpScreenEnabled','chatScreenEnabled'
];
function addNodeManual() {
  const id = document.getElementById('man_id').value.trim();
  const nm = document.getElementById('man_name').value.trim();
  if (!id) return;
  fetch('/api/add_node?id=' + encodeURIComponent(id) + '&name=' + encodeURIComponent(nm)).then(()=>refreshState());
}

function showTab(n) {
  document.querySelectorAll('.tab').forEach((t,i)=>t.classList.toggle('active', i===n));
  document.querySelectorAll('.panel').forEach((p,i)=>p.classList.toggle('active', i===n));
}

function loadCfg() {
  fetch('/api/config').then(r=>r.json()).then(d=>{
    fields.forEach(k=>{
      const el = document.getElementById(k);
      if (!el || d[k] === undefined) return;
      if (el.type === 'checkbox') el.checked = !!d[k];
      else el.value = d[k];
    });
  });
}

function saveAll() {
  const params = new URLSearchParams();
  fields.forEach(k=>{
    const el = document.getElementById(k);
    if (!el) return;
    params.append(k, el.type === 'checkbox' ? (el.checked ? '1' : '0') : el.value);
  });
  fetch('/api/save', {method:'POST', body:params}).then(()=>{
    alert('Настройки сохранены! Плата перезагружается...');
  });
}

function setBrightLive() {
  const ib = document.getElementById('internalOledBrightness').value;
  const eb = document.getElementById('extDispBrightness').value;
  fetch('/api/brightness?int=' + ib + '&ext=' + eb);
}

function apiCmd(url, btn) {
  if (btn) {
    const old = btn.innerText;
    btn.innerText = 'Поиск в эфире...';
    btn.disabled = true;
    setTimeout(()=>{ btn.innerText = old; btn.disabled = false; refreshState(); }, 3000);
  }
  fetch(url).then(()=>refreshState());
}


function getPhoneGeo() {
  if (!navigator.geolocation) return alert('Геолокация не поддерживается');
  navigator.geolocation.getCurrentPosition(pos=>{
    document.getElementById('fixedLat').value = pos.coords.latitude.toFixed(5);
    document.getElementById('fixedLon').value = pos.coords.longitude.toFixed(5);
    document.getElementById('coordSource').value = '2';
    alert('Координаты получены из браузера! Нажмите Сохранить.');
  }, err=>alert('Ошибка GPS браузера: ' + err.message));
}

function sendChat(mode) {
  const inp = document.getElementById('chat_in');
  const txt = inp.value.trim();
  if (!txt) return;
  inp.value = '';
  const to = document.getElementById('chat_to').value;
  fetch('/api/chat?mode=' + mode + '&to=' + encodeURIComponent(to) + '&msg=' + encodeURIComponent(txt)).then(()=>refreshState());
}


function toggleNode(id, chk) {
  fetch('/api/node_sel?id=' + encodeURIComponent(id) + '&sel=' + (chk ? '1' : '0'));
}

function refreshState() {
  fetch('/api/state').then(r=>r.json()).then(s=>{
    document.getElementById('st_gps_t').innerText = s.gpsTime;
    document.getElementById('st_net_t').innerText = s.netTime;
    document.getElementById('st_sats').innerText = s.sats;
    document.getElementById('st_acc').innerText = s.acc;
    document.getElementById('st_in').innerText = s.homeStr;
    let wi = '';
    const c = s.wCode;
    if (c === 0) wi = '&#9728;&#65039;';
    else if (c >= 1 && c <= 3) wi = '&#9925;';
    else if (c >= 45 && c <= 48) wi = '&#127787;&#65039;';
    else if ((c >= 51 && c <= 67) || (c >= 80 && c <= 82)) wi = '&#127783;&#65039;';
    else if ((c >= 71 && c <= 77) || (c >= 85 && c <= 86)) wi = '&#10052;&#65039;';
    else if (c >= 95) wi = '&#9928;&#65039;';
    document.getElementById('st_out').innerHTML = s.netStr + ' ' + wi;
    document.getElementById('st_ip').innerText = s.ip;
    document.getElementById('st_mq').innerText = s.mqtt ? 'ONLINE' : 'OFF';
    document.getElementById('btn_r1').innerText = 'Реле 1: ' + (s.r1 ? 'ON' : 'OFF');
    document.getElementById('btn_r2').innerText = 'Реле 2: ' + (s.r2 ? 'ON' : 'OFF');

        document.getElementById('nodes_tbl').innerHTML = s.nodes.map(n=>`<tr>
      <td><input type="checkbox" ${n.sel?'checked':''} onchange="toggleNode('${n.id}', this.checked)"></td>
      <td><b>${n.name}</b></td><td>${n.id}</td><td>${n.via}</td><td>${n.th}</td><td>${n.rssi}</td>
    </tr>`).join('');

    const sel = document.getElementById('chat_to');
    const curVal = sel.value;
    sel.innerHTML = '<option value="broadcast">Общий канал</option>' +
      s.nodes.map(n=>`<option value="${n.id}">ЛС: ${n.name} (${n.id})</option>`).join('');
    if ([...sel.options].some(o=>o.value===curVal)) sel.value = curVal;
  });
}

loadCfg();
refreshState();
setInterval(refreshState, 2500);
</script>
</body>
</html>
)rawliteral";

String jsonEsc(const String &s) {
  String out = s;
  out.replace("\\", "\\\\");
  out.replace("\"", "\\\"");
  out.replace("\n", " ");
  return out;
}

void initWebServer() {
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_HTML);
  });

  server.on("/api/config", HTTP_GET, []() {
    String j = "{";
    j += "\"wifiSsid\":\"" + jsonEsc(cfg.wifiSsid) + "\",";
    j += "\"wifiPass\":\"" + jsonEsc(cfg.wifiPass) + "\",";
    j += "\"ntpPool\":\"" + jsonEsc(cfg.ntpPool) + "\",";
    j += "\"gmtOffsetSec\":" + String(cfg.gmtOffsetSec) + ",";
    j += "\"ntpServerEnabled\":" + String(cfg.ntpServerEnabled ? 1 : 0) + ",";
    j += "\"imperialUnits\":" + String(cfg.imperialUnits ? 1 : 0) + ",";
    j += "\"mascotEmotion\":" + String(cfg.mascotEmotion) + ",";
    j += "\"mascotPhrase\":\"" + jsonEsc(cfg.mascotPhrase) + "\",";
    j += "\"buzzerPin\":" + String(cfg.buzzerPin) + ",";
    j += "\"alarmEnabled\":" + String(cfg.alarmEnabled ? 1 : 0) + ",";
    j += "\"alarmHour\":" + String(cfg.alarmHour) + ",";
    j += "\"alarmMin\":" + String(cfg.alarmMin) + ",";
    j += "\"alarmText\":\"" + jsonEsc(cfg.alarmText) + "\",";
    j += "\"aiGatewayEnabled\":" + String(cfg.aiGatewayEnabled ? 1 : 0) + ",";
    j += "\"pcHostIp\":\"" + jsonEsc(cfg.pcHostIp) + "\",";
    j += "\"koboldPort\":" + String(cfg.koboldPort) + ",";
    j += "\"bridgePort\":" + String(cfg.bridgePort) + ",";
    j += "\"forwardLoraToVoice\":" + String(cfg.forwardLoraToVoice ? 1 : 0) + ",";
    j += "\"relay1Pin\":" + String(cfg.relay1Pin) + ",";
    j += "\"relay1Name\":\"" + jsonEsc(cfg.relay1Name) + "\",";
    j += "\"relay2Pin\":" + String(cfg.relay2Pin) + ",";
    j += "\"relay2Name\":\"" + jsonEsc(cfg.relay2Name) + "\",";
    j += "\"gpsEnabled\":" + String(cfg.gpsEnabled ? 1 : 0) + ",";
    j += "\"gpsPwrPin\":" + String(cfg.gpsPwrPin) + ",";
    j += "\"gpsRxPin\":" + String(cfg.gpsRxPin) + ",";
    j += "\"gpsTxPin\":" + String(cfg.gpsTxPin) + ",";
    j += "\"coordSource\":" + String(cfg.coordSource) + ",";
    j += "\"fixedLat\":" + String(cfg.fixedLat, 5) + ",";
    j += "\"fixedLon\":" + String(cfg.fixedLon, 5) + ",";
    j += "\"sensorBaroModel\":" + String(cfg.sensorBaroModel) + ",";
    j += "\"sensorHumModel\":" + String(cfg.sensorHumModel) + ",";
    j += "\"tempOffset\":" + String(cfg.tempOffset, 1) + ",";
    j += "\"sensorSdaPin\":" + String(cfg.sensorSdaPin) + ",";
    j += "\"sensorSclPin\":" + String(cfg.sensorSclPin) + ",";
    j += "\"loraEnabled\":" + String(cfg.loraEnabled ? 1 : 0) + ",";
    j += "\"loraFreq\":" + String(cfg.loraFreq, 3) + ",";
    j += "\"loraModemPreset\":" + String(cfg.loraModemPreset) + ",";
    j += "\"loraRole\":" + String(cfg.loraRole) + ",";
    j += "\"nodeShortName\":\"" + jsonEsc(cfg.nodeShortName) + "\",";
    j += "\"mqttEnabled\":" + String(cfg.mqttEnabled ? 1 : 0) + ",";
    j += "\"mqttServer\":\"" + jsonEsc(cfg.mqttServer) + "\",";
    j += "\"mqttPort\":" + String(cfg.mqttPort) + ",";
    j += "\"mqttUser\":\"" + jsonEsc(cfg.mqttUser) + "\",";
    j += "\"mqttPass\":\"" + jsonEsc(cfg.mqttPass) + "\",";
    j += "\"mqttTopic\":\"" + jsonEsc(cfg.mqttTopic) + "\",";
    j += "\"mqttBridgeLora\":" + String(cfg.mqttBridgeLora ? 1 : 0) + ",";
    j += "\"internalOledEnabled\":" + String(cfg.internalOledEnabled ? 1 : 0) + ",";
    j += "\"internalOledMirror\":" + String(cfg.internalOledMirror ? 1 : 0) + ",";
    j += "\"internalOledBrightness\":" + String(cfg.internalOledBrightness) + ",";
    j += "\"extDispBus\":" + String(cfg.extDispBus) + ",";
    j += "\"extDispChip\":" + String(cfg.extDispChip) + ",";
    j += "\"extDispW\":" + String(cfg.extDispW) + ",";
    j += "\"extDispH\":" + String(cfg.extDispH) + ",";
    j += "\"extDispBrightness\":" + String(cfg.extDispBrightness) + ",";
    j += "\"extDispSdaMosi\":" + String(cfg.extDispSdaMosi) + ",";
    j += "\"extDispSclSclk\":" + String(cfg.extDispSclSclk) + ",";
    j += "\"extDispCs\":" + String(cfg.extDispCs) + ",";
    j += "\"extDispDc\":" + String(cfg.extDispDc) + ",";
    j += "\"extDispRst\":" + String(cfg.extDispRst) + ",";
    j += "\"extDispBl\":" + String(cfg.extDispBl) + ",";
    j += "\"btnPin\":" + String(cfg.btnPin) + ",";
    j += "\"carouselSec\":" + String(cfg.carouselSec) + ",";
    j += "\"faceScreenEnabled\":" + String(cfg.faceScreenEnabled ? 1 : 0) + ",";
    j += "\"clockScreenEnabled\":" + String(cfg.clockScreenEnabled ? 1 : 0) + ",";
    j += "\"ntpScreenEnabled\":" + String(cfg.ntpScreenEnabled ? 1 : 0) + ",";
    j += "\"chatScreenEnabled\":" + String(cfg.chatScreenEnabled ? 1 : 0);
    j += "}";
    server.send(200, "application/json", j);
  });
  server.on("/api/state", HTTP_GET, []() {
    time_t gpsLoc = (getCurrentGpsEpoch() > 0) ? (getCurrentGpsEpoch() + cfg.gmtOffsetSec) : 0;
    time_t netLoc = (getCurrentNetEpoch() > 0) ? (getCurrentNetEpoch() + cfg.gmtOffsetSec) : 0;
    String homeStr = fmtTemp(state.homeTemp) + " / " + (isnan(state.homeHum) ? "--" : String(state.homeHum, 0) + "%");
    String netStr  = fmtTemp(state.netTemp)  + " / " + (isnan(state.netHum)  ? "--" : String(state.netHum, 0) + "%");

    String j = "{";
    j += "\"gpsTime\":\"" + formatTimeHMS(gpsLoc) + "\",";
    j += "\"netTime\":\"" + formatTimeHMS(netLoc) + "\",";
    j += "\"sats\":" + String(state.gpsSats) + ",";
    j += "\"acc\":\"" + fmtDist(state.accuracyMeters) + "\",";
    j += "\"homeStr\":\"" + jsonEsc(homeStr) + "\",";
    j += "\"netStr\":\"" + jsonEsc(netStr) + "\",";
    j += "\"wCode\":" + String(state.netWeatherCode) + ",";
    j += "\"ip\":\"" + state.ipAddress + "\",";
    j += "\"mqtt\":" + String(state.mqttConnected ? 1 : 0) + ",";
    j += "\"r1\":" + String(state.relay1State ? 1 : 0) + ",";
    j += "\"r2\":" + String(state.relay2State ? 1 : 0) + ",";
    j += "\"chat\":[";
    for (size_t i = 0; i < state.chatHistory.size(); i++) {
      if (i > 0) j += ",";
      const auto &m = state.chatHistory.at(i);
      j += "{\"t\":\"" + m.timeStr + "\",\"s\":\"" + jsonEsc(m.sender) + "\",\"txt\":\"" + jsonEsc(m.text) + "\"}";
    }
    j += "],\"nodes\":[";
    for (size_t i = 0; i < state.loraNodes.size(); i++) {
      if (i > 0) j += ",";
      const auto &n = state.loraNodes.at(i);
      String th = fmtTemp(n.temp) + " / " + (isnan(n.hum) ? "--" : String(n.hum, 0) + "%");
      j += "{\"id\":\"" + jsonEsc(n.id) + "\",\"name\":\"" + jsonEsc(n.shortName) + "\",\"via\":\"" + n.via + "\",";
      j += "\"th\":\"" + jsonEsc(th) + "\",\"rssi\":" + String(n.rssi) + ",\"sel\":" + String(n.selectedForScreen ? 1 : 0) + "}";
    }
    j += "]}";
    server.send(200, "application/json", j);
  });
  server.on("/api/save", HTTP_POST, []() {
    if (server.hasArg("wifiSsid")) strlcpy(cfg.wifiSsid, server.arg("wifiSsid").c_str(), sizeof(cfg.wifiSsid));
    if (server.hasArg("wifiPass")) strlcpy(cfg.wifiPass, server.arg("wifiPass").c_str(), sizeof(cfg.wifiPass));
    if (server.hasArg("ntpPool"))  strlcpy(cfg.ntpPool, server.arg("ntpPool").c_str(), sizeof(cfg.ntpPool));
    if (server.hasArg("gmtOffsetSec")) cfg.gmtOffsetSec = server.arg("gmtOffsetSec").toInt();
    if (server.hasArg("ntpServerEnabled")) cfg.ntpServerEnabled = (server.arg("ntpServerEnabled") == "1");
    if (server.hasArg("imperialUnits")) cfg.imperialUnits = (server.arg("imperialUnits") == "1");
    if (server.hasArg("mascotEmotion")) cfg.mascotEmotion = server.arg("mascotEmotion").toInt();
    if (server.hasArg("mascotPhrase")) strlcpy(cfg.mascotPhrase, server.arg("mascotPhrase").c_str(), sizeof(cfg.mascotPhrase));
    if (server.hasArg("buzzerPin")) cfg.buzzerPin = server.arg("buzzerPin").toInt();
    if (server.hasArg("alarmEnabled")) cfg.alarmEnabled = (server.arg("alarmEnabled") == "1");
    if (server.hasArg("alarmHour")) cfg.alarmHour = server.arg("alarmHour").toInt();
    if (server.hasArg("alarmMin")) cfg.alarmMin = server.arg("alarmMin").toInt();
    if (server.hasArg("alarmText")) strlcpy(cfg.alarmText, server.arg("alarmText").c_str(), sizeof(cfg.alarmText));
    if (server.hasArg("aiGatewayEnabled")) cfg.aiGatewayEnabled = (server.arg("aiGatewayEnabled") == "1");
    if (server.hasArg("pcHostIp")) strlcpy(cfg.pcHostIp, server.arg("pcHostIp").c_str(), sizeof(cfg.pcHostIp));
    if (server.hasArg("koboldPort")) cfg.koboldPort = server.arg("koboldPort").toInt();
    if (server.hasArg("bridgePort")) cfg.bridgePort = server.arg("bridgePort").toInt();
    if (server.hasArg("forwardLoraToVoice")) cfg.forwardLoraToVoice = (server.arg("forwardLoraToVoice") == "1");
    if (server.hasArg("relay1Pin")) cfg.relay1Pin = server.arg("relay1Pin").toInt();
    if (server.hasArg("relay1Name")) strlcpy(cfg.relay1Name, server.arg("relay1Name").c_str(), sizeof(cfg.relay1Name));
    if (server.hasArg("relay2Pin")) cfg.relay2Pin = server.arg("relay2Pin").toInt();
    if (server.hasArg("relay2Name")) strlcpy(cfg.relay2Name, server.arg("relay2Name").c_str(), sizeof(cfg.relay2Name));
    if (server.hasArg("gpsEnabled")) cfg.gpsEnabled = (server.arg("gpsEnabled") == "1");
    if (server.hasArg("gpsPwrPin")) cfg.gpsPwrPin = server.arg("gpsPwrPin").toInt();
    if (server.hasArg("gpsRxPin")) cfg.gpsRxPin = server.arg("gpsRxPin").toInt();
    if (server.hasArg("gpsTxPin")) cfg.gpsTxPin = server.arg("gpsTxPin").toInt();
    if (server.hasArg("coordSource")) cfg.coordSource = server.arg("coordSource").toInt();
    if (server.hasArg("fixedLat")) cfg.fixedLat = server.arg("fixedLat").toDouble();
    if (server.hasArg("fixedLon")) cfg.fixedLon = server.arg("fixedLon").toDouble();
    if (server.hasArg("sensorBaroModel")) cfg.sensorBaroModel = server.arg("sensorBaroModel").toInt();
    if (server.hasArg("sensorHumModel")) cfg.sensorHumModel = server.arg("sensorHumModel").toInt();
    if (server.hasArg("tempOffset")) cfg.tempOffset = server.arg("tempOffset").toFloat();
    if (server.hasArg("sensorSdaPin")) cfg.sensorSdaPin = server.arg("sensorSdaPin").toInt();
    if (server.hasArg("sensorSclPin")) cfg.sensorSclPin = server.arg("sensorSclPin").toInt();
    if (server.hasArg("loraEnabled")) cfg.loraEnabled = (server.arg("loraEnabled") == "1");
    if (server.hasArg("loraFreq")) cfg.loraFreq = server.arg("loraFreq").toFloat();
    if (server.hasArg("loraModemPreset")) cfg.loraModemPreset = server.arg("loraModemPreset").toInt();
    if (server.hasArg("loraRole")) cfg.loraRole = server.arg("loraRole").toInt();
    if (server.hasArg("nodeShortName")) strlcpy(cfg.nodeShortName, server.arg("nodeShortName").c_str(), sizeof(cfg.nodeShortName));
    if (server.hasArg("mqttEnabled")) cfg.mqttEnabled = (server.arg("mqttEnabled") == "1");
    if (server.hasArg("mqttServer")) strlcpy(cfg.mqttServer, server.arg("mqttServer").c_str(), sizeof(cfg.mqttServer));
    if (server.hasArg("mqttPort")) cfg.mqttPort = server.arg("mqttPort").toInt();
    if (server.hasArg("mqttUser")) strlcpy(cfg.mqttUser, server.arg("mqttUser").c_str(), sizeof(cfg.mqttUser));
    if (server.hasArg("mqttPass")) strlcpy(cfg.mqttPass, server.arg("mqttPass").c_str(), sizeof(cfg.mqttPass));
    if (server.hasArg("mqttTopic")) strlcpy(cfg.mqttTopic, server.arg("mqttTopic").c_str(), sizeof(cfg.mqttTopic));
    if (server.hasArg("mqttBridgeLora")) cfg.mqttBridgeLora = (server.arg("mqttBridgeLora") == "1");
    if (server.hasArg("internalOledEnabled")) cfg.internalOledEnabled = (server.arg("internalOledEnabled") == "1");
    if (server.hasArg("internalOledMirror")) cfg.internalOledMirror = (server.arg("internalOledMirror") == "1");
    if (server.hasArg("internalOledBrightness")) cfg.internalOledBrightness = server.arg("internalOledBrightness").toInt();
    if (server.hasArg("extDispBus")) cfg.extDispBus = server.arg("extDispBus").toInt();
    if (server.hasArg("extDispChip")) cfg.extDispChip = server.arg("extDispChip").toInt();
    if (server.hasArg("extDispW")) cfg.extDispW = server.arg("extDispW").toInt();
    if (server.hasArg("extDispH")) cfg.extDispH = server.arg("extDispH").toInt();
    if (server.hasArg("extDispBrightness")) cfg.extDispBrightness = server.arg("extDispBrightness").toInt();
    if (server.hasArg("extDispSdaMosi")) cfg.extDispSdaMosi = server.arg("extDispSdaMosi").toInt();
    if (server.hasArg("extDispSclSclk")) cfg.extDispSclSclk = server.arg("extDispSclSclk").toInt();
    if (server.hasArg("extDispCs")) cfg.extDispCs = server.arg("extDispCs").toInt();
    if (server.hasArg("extDispDc")) cfg.extDispDc = server.arg("extDispDc").toInt();
    if (server.hasArg("extDispRst")) cfg.extDispRst = server.arg("extDispRst").toInt();
    if (server.hasArg("extDispBl")) cfg.extDispBl = server.arg("extDispBl").toInt();
    if (server.hasArg("btnPin")) cfg.btnPin = server.arg("btnPin").toInt();
    if (server.hasArg("carouselSec")) cfg.carouselSec = server.arg("carouselSec").toInt();
    if (server.hasArg("faceScreenEnabled")) cfg.faceScreenEnabled = (server.arg("faceScreenEnabled") == "1");
    if (server.hasArg("clockScreenEnabled")) cfg.clockScreenEnabled = (server.arg("clockScreenEnabled") == "1");
    if (server.hasArg("ntpScreenEnabled")) cfg.ntpScreenEnabled = (server.arg("ntpScreenEnabled") == "1");
    if (server.hasArg("chatScreenEnabled")) cfg.chatScreenEnabled = (server.arg("chatScreenEnabled") == "1");

    saveConfig();
    server.send(200, "text/plain", "OK");
    delay(300);
    ESP.restart();
  });

  server.on("/api/brightness", HTTP_GET, []() {
    if (server.hasArg("int")) cfg.internalOledBrightness = server.arg("int").toInt();
    if (server.hasArg("ext")) cfg.extDispBrightness = server.arg("ext").toInt();
    state.brightnessDirty = true;
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/scan_nodes", HTTP_GET, []() { triggerNodeScan(); server.send(200, "text/plain", "OK"); });
  server.on("/api/next_slide", HTTP_GET, []() { state.nextSlideRequested = true; server.send(200, "text/plain", "OK"); });
  server.on("/api/wake_ai", HTTP_GET, []() { triggerJarvisWake(); server.send(200, "text/plain", "OK"); });

  server.on("/api/relay", HTTP_GET, []() {
    int id = server.arg("id").toInt();
    if (id == 1) setRelayState(1, !state.relay1State);
    else if (id == 2) setRelayState(2, !state.relay2State);
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/timer", HTTP_GET, []() {
    uint32_t sec = server.arg("sec").toInt();
    if (sec > 0) startTimerSec(sec); else stopTimer();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/node_sel", HTTP_GET, []() {
    String id = server.arg("id");
    bool sel = (server.arg("sel") == "1");
    for (auto &n : state.loraNodes) { if (n.id == id) n.selectedForScreen = sel; }
    saveSelectedLoraIds();
    rebuildCarousel();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/add_node", HTTP_GET, []() {
    addManualLoraNode(server.arg("id"), server.arg("name"));
    rebuildCarousel();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/chat", HTTP_GET, []() {
    String mode = server.arg("mode");
    String msg = server.arg("msg");
    String toId = server.hasArg("to") ? server.arg("to") : "broadcast";
    if (msg.length() > 0) {
      addChatMessage(toId == "broadcast" ? "ВЫ" : ("ВЫ -> " + toId), msg, false);
      if (mode == "ai") askKoboldAi(msg);
      else sendLoraTextMessage(msg, toId);
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/face", HTTP_GET, []() {
    if (server.hasArg("emo")) cfg.mascotEmotion = server.arg("emo").toInt();
    if (server.hasArg("phrase")) state.facePhraseRuntime = server.arg("phrase");
    if (server.hasArg("voice")) { state.voiceListening = (server.arg("voice") == "1"); state.voiceActiveUntil = millis() + 8000; }
    server.send(200, "text/plain", "OK");
  });

  server.begin();
}

void handleWebServer() { server.handleClient(); }

#endif
