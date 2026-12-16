#ifndef WEB_PORTAL_H
#define WEB_PORTAL_H
#include <Arduino.h>
#include <WebServer.h>
#include <DNSServer.h>
#include "Config.h"
DNSServer captiveDns;
static bool captiveDnsActive = false;
static unsigned long lastGuestMsgMs = 0;
#include "Sensors.h"
#include "NTP_Clock.h"
#include "AI_Bridge.h"
#include "LoRa_Mesh.h"
#include "Display_UI.h"
#include "Storage_Audit.h"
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
  input[type="number"] { -moz-appearance: textfield; }
  input[type="number"]::-webkit-outer-spin-button, input[type="number"]::-webkit-inner-spin-button { -webkit-appearance: none; margin: 0; }
  input[type="checkbox"] { width: 17px; height: 17px; margin-right: 7px; accent-color: #38bdf8; color-scheme: dark; cursor: pointer; flex-shrink: 0; }
  .chk { display: flex; align-items: center; margin-top: 8px; font-size: 13px; color: #e2e8f0; cursor: pointer; }
  button { background: #0284c7; color: #fff; border: none; padding: 8px 14px; border-radius: 5px; cursor: pointer; font-size: 13px; font-weight: 600; margin-top: 8px; }
  button:hover { background: #0369a1; }
  button.sec { background: #334155; }
  button.warn { background: #d97706; }
  button.ok { background: #059669; }
  .qbtn { display: inline-flex; align-items: center; justify-content: center; width: 16px; height: 16px; border-radius: 50%; background: #334155; color: #38bdf8; font-size: 11px; font-weight: 700; cursor: pointer; margin-left: 4px; border: 1px solid #475569; vertical-align: middle; }
  .qbtn:hover { background: #0284c7; color: #fff; }
  .chat-box { height: 180px; overflow-y: auto; background: #0f172a; border: 1px solid #334155; padding: 8px; border-radius: 5px; font-size: 13px; margin-bottom: 8px; }
  .msg { margin-bottom: 5px; }
  .msg b { color: #38bdf8; }
  table { width: 100%; border-collapse: collapse; font-size: 12px; margin-top: 6px; }
  th, td { border-bottom: 1px solid #334155; padding: 6px 4px; text-align: left; }
  .stat-val { font-size: 18px; font-weight: 700; color: #f8fafc; }
</style>
</head>
<body>
<div style="display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:8px;margin-bottom:10px;">
  <h2 style="margin:0;">Mesh + NTP + AI Station</h2>
  <div style="display:flex;gap:6px;align-items:center;">
    <select id="hw_preset" style="width:165px;margin:0;" onchange="applyPreset(this.value)">
      <option value="">Пресет платы...</option>
      <option value="zero">Сброс в 0 (Чистый)</option>
      <option value="v43">Heltec V4.3 (Часы)</option>
      <option value="v3">Heltec V3</option>
      <option value="c3">ESP32-C3 + E22</option>
      <option value="s3m">ESP32-S3 Mini + E22</option>
      <option value="cls">ESP32 Classic</option>
      <option value="clse">ESP32 Classic + E22</option>
    </select>
    <select id="uiLang" style="width:76px;margin:0;" onchange="setUiLang(this.value)">
      <option value="0">РУС</option>
      <option value="1">ENG</option>
    </select>
    <button class="sec" style="margin:0;padding:7px 11px;" onclick="toggleGear()" title="Выбор активных модулей">⚙️</button>
  </div>
</div>
<div id="gear_box" style="display:none;background:#1e293b;border:1px solid #38bdf8;border-radius:8px;padding:10px;margin-bottom:10px;">
  <div style="display:grid;grid-template-columns:repeat(auto-fit,minmax(160px,1fr));gap:6px;">
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="1" onchange="syncMods()"> Радио LoRa</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="2" onchange="syncMods()"> Брокер MQTT</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="4" onchange="syncMods()"> Датчики и GPS</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="8" onchange="syncMods()"> Внешний экран / ТВ</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="16" onchange="syncMods()"> Реле и LED (I2C)</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="32" onchange="syncMods()"> ИИ-шлюз / Звук</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="64" onchange="syncMods()"> Гостевой AP и SD</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="128" onchange="syncMods()"> Авто / БК</label>
  </div>
</div>
<div class="tabs">
  <button class="tab active" onclick="showTab(0)">Обзор и Чат</button>
  <button class="tab" data-mod="3" onclick="showTab(1)">Мешка и MQTT</button>
  <button class="tab" data-mod="4" onclick="showTab(2)">Датчики и GPS</button>
  <button class="tab" data-mod="8" onclick="showTab(3)">Экраны и ТВ</button>
  <button class="tab" data-mod="16" onclick="showTab(4)">Реле и LED</button>
  <button class="tab" data-mod="64" onclick="showTab(5)">Память и Файлы</button>
  <button class="tab" onclick="showTab(6)">Ассистент и Сеть</button>
  <button class="tab" data-mod="128" onclick="showTab(7)" style="display:none;">Авто / БК</button>
</div>
<div class="panel active" id="p0">
  <div class="grid">
    <div class="card">
      <h4>Время, Спутники и Питание</h4>
      <div style="display:flex;align-items:center;justify-content:space-between;gap:4px;">
        <div style="font-size:12.5px;line-height:1.65;">
          <div>GPS: <b id="st_gps_t">--:--:--</b> <button id="sb_1" class="sec" style="margin:0;padding:1px 6px;font-size:11px;" onclick="syncTimeSrc(1)" title="Синхр. по GPS (Зелёный=Авто, Синий=Вручную)">↻</button></div>
          <div>NET: <b id="st_net_t">--:--:--</b> <button id="sb_2" class="sec" style="margin:0;padding:1px 6px;font-size:11px;" onclick="syncTimeSrc(2)" title="Синхр. по NTP (Зелёный=Авто, Синий=Вручную)">↻</button></div>
          <div>LoRa: <b id="st_lora_t">--:--:--</b> <button id="sb_3" class="sec" style="margin:0;padding:1px 6px;font-size:11px;" onclick="syncTimeSrc(3)" title="Синхр. по LoRa (Зелёный=Авто, Синий=Вручную)">↻</button></div>
          <div>Сист.: <b id="st_sys_t">--:--:--</b> <button id="sb_4" class="sec" style="margin:0;padding:1px 6px;font-size:11px;" onclick="syncTimeSrc(4)" title="Передать время браузера в ESP32 (Синий=Вручную)">↻</button></div>
        </div>
        <div style="font-size:48px;color:#38bdf8;line-height:1;user-select:none;">}</div>
        <div style="text-align:center;"><div style="font-size:11px;color:#94a3b8;">Время ESP</div><div class="stat-val" id="st_esp_t">--:--:--</div></div>
      </div>
      <div style="font-size:12px;color:#94a3b8;margin-top:4px;">Спутники: <b id="st_sats">0</b> | Точность: <b id="st_acc">--</b></div>
      <div style="font-size:12px;color:#4ade80;margin-top:3px;" id="st_pwr">USB: -- | АКБ: -- | Solar: --</div>
      <div style="font-size:12px;color:#fbbf24;margin-top:3px;display:none;" id="st_tmr_alm"></div>
    </div>
    <div class="card">
      <h4>Погода (Я / Улица)</h4>
      <div>Я: <span class="stat-val" id="st_in">--</span></div>
      <div style="font-size:12px;color:#38bdf8;margin-top:2px;" id="st_in_ext">--</div>
      <div style="font-size:12px;color:#38bdf8;margin-top:2px;" id="st_in_ext">--</div>
      <div style="margin-top:4px;">Улица: <span class="stat-val" id="st_out">--</span> <span id="st_out_ico" style="cursor:help;"></span> <span id="st_out_wnd" style="font-size:13px;color:#38bdf8;margin-left:4px;"></span></div>
     <div style="font-size:12px;color:#94a3b8;margin-top:4px;">IP: <b id="st_ip">0.0.0.0</b> | MQTT: <b id="st_mq">OFF</b> | <span onclick="document.getElementById('traf_modal').style.display='flex'" style="cursor:pointer;color:#38bdf8;text-decoration:underline;">LoRa RX/TX: <b id="st_lcnt">0/0</b></span></div>
      <div style="font-size:11px;color:#38bdf8;margin-top:2px;" id="st_ldbg">--</div>
    </div>
    <div class="card">
      <h4>Быстрые действия</h4>
      <button class="ok" onclick="apiCmd('/api/scan_nodes')">Поиск нод (LoRa + MQTT)</button>
      <button class="sec" onclick="apiCmd('/api/next_slide')">Следующий слайд</button>
      <button class="warn" onclick="apiCmd('/api/wake_ai')">Джарвис: Слушаю (О_о)</button>
      <button class="sec" onclick="openSysLogs()">Logs</button>
      <div style="margin-top:6px;">
        <button class="sec" id="btn_r1" onclick="apiCmd('/api/relay?id=1')">Реле 1: OFF</button>
        <button class="sec" id="btn_r2" onclick="apiCmd('/api/relay?id=2')">Реле 2: OFF</button>
      </div>
    </div>
  </div>
  <div style="display:grid; grid-template-columns: repeat(auto-fit, minmax(310px, 1fr)); gap:10px; margin-top:10px;">
    <div class="card">
      <h4>Чат ( <span id="ind_lora" style="color:#64748b;" title="LoRa">●</span> LoRa / <span id="ind_mq" style="color:#64748b;" title="MQTT">●</span> MQTT / <span id="ind_ai" style="color:#64748b;" title="Кобольд ИИ">●</span> Кобольд / <span id="ind_lan" style="color:#64748b;" title="Локальная сеть">●</span> Лок. )</h4>
      <div class="chat-box" id="chat_box"></div>
      <div style="display:flex;gap:6px;">
        <select id="chat_to" style="width:165px;">
          <option value="broadcast">Общий канал</option>
        </select>
        <input type="text" id="chat_in" placeholder="Сообщение в эфир или вопрос ИИ...">
        <button id="btn_send_air" onclick="sendChat('lora')">В Эфир</button>
        <button id="btn_send_ai" class="ok" onclick="sendChat('ai')">Спросить ИИ</button>
      </div>
    </div>
    <div class="card">
      <h4>Активные ноды (LoRa / MQTT)</h4>
      <div style="max-height:225px; overflow-y:auto;">
        <table>
        <thead><tr><th>Длинное имя</th><th>Короткое</th><th>ID</th><th>Канал</th><th>RSSI</th><th>С/Ш</th><th>Был</th></tr></thead>
   <tbody id="home_nodes_tbl"></tbody>
        </table>
      </div>
    </div>
  </div>
</div>
<div class="panel" id="p1">
  <div class="grid">
     <div class="card">
      <h4>Meshtastic: Пользователь и Устройство</h4>
      <div style="display:flex;gap:8px;flex-wrap:wrap;">
        <label class="chk" style="margin:0;"><input type="checkbox" id="loraEnabled"> Радио LoRa</label>
        <label class="chk" style="margin:0;"><input type="checkbox" id="loraTxEnabled"> Передача TX</label>
      </div>
      <label>Короткое имя (4 симв.) / Длинное имя</label>
      <div style="display:flex;gap:4px;">
        <input type="text" maxlength="4" id="nodeShortName" style="width:85px;" placeholder="684c">
        <input type="text" maxlength="30" id="nodeLongName" placeholder="Meshtastic 684c">
      </div>
      <label class="chk"><input type="checkbox" id="loraUnlicensed"> Нелицензированный оператор (HAM)</label>
      <label>Роль устройства (Device Role)</label>
      <select id="loraRole">
        <option value="0">CLIENT (Клиент + ретрансляция)</option>
        <option value="1">CLIENT_MUTE (Без ретрансляции)</option>
        <option value="2">ROUTER (Маршрутизатор)</option>
        <option value="3">ROUTER_LATE (Маршрутизатор досылки)</option>
        <option value="4">REPEATER (Ретранслятор)</option>
        <option value="5">TRACKER (Трекер)</option>
        <option value="6">SENSOR (Метеодатчик)</option>
      </select>
      <label>Режим ретрансляции (Rebroadcast Mode)</label>
      <select id="loraRebroadcast">
        <option value="0">ALL (Все пакеты сети)</option>
        <option value="1">ALL_SKIP_DECODING (Без расшифровки)</option>
        <option value="2">LOCAL_ONLY (Только свой канал)</option>
        <option value="3">KNOWN_ONLY (Только известные ноды)</option>
      </select>
      <label>Имя Канала 0 / Ключ PSK (Base64)</label>
      <div style="display:flex;gap:4px;">
        <input type="text" id="loraChanName" placeholder="LongFast">
        <input type="text" id="loraChanPsk" placeholder="AQ==">
      </div>
      <div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:4px;">
        <label class="chk" style="margin:0;"><input type="checkbox" id="loraChanUplink"> Uplink MQTT</label>
        <label class="chk" style="margin:0;"><input type="checkbox" id="loraChanDownlink"> Downlink MQTT</label>
        <label class="chk" style="margin:0;"><input type="checkbox" id="loraOkToMqtt"> OK to MQTT</label>
      </div>
      <label>Интервал NodeInfo (сек) / Позиции (сек)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" min="30" max="86400" id="loraBeaconSec" title="NodeInfo (сек)">
        <input type="number" min="30" max="86400" id="loraPosSec" title="Position (сек)">
      </div>
      <div style="border-top:1px solid #334155;margin-top:8px;padding-top:6px;">
        <b style="font-size:12px;color:#38bdf8;">Безопасность и ключи (PKI Curve25519)</b>
        <label>Публичный ключ (Public Key)</label>
        <div style="display:flex;gap:4px;">
          <input type="text" id="loraPubKey" readonly style="font-family:monospace;font-size:11px;color:#4ade80;">
          <button type="button" class="sec" style="margin:2px 0 0 0;padding:4px 8px;" onclick="copyKey('loraPubKey')">Копия</button>
        </div>
        <label>Приватный ключ (Private Key / Бэкап)</label>
        <div style="display:flex;gap:4px;">
          <input type="password" id="loraPrivKey" style="font-family:monospace;font-size:11px;">
          <button type="button" class="sec" title="Показать / скрыть ключ" style="margin:2px 0 0 0;padding:4px 8px;" onclick="togglePrivKey()"><svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" style="vertical-align:middle;"><path d="M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z"/><circle cx="12" cy="12" r="3"/></svg></button>
          <button type="button" class="sec" style="margin:2px 0 0 0;padding:4px 8px;" onclick="copyKey('loraPrivKey')">Копия</button>
        </div>
        <div style="display:flex;justify-content:space-between;align-items:center;margin-top:4px;gap:4px;">
          <label class="chk" style="margin:0;font-size:11px;"><input type="checkbox" id="loraAllowLegacyDm"> Legacy ЛС (PSK)</label>
          <button type="button" class="warn" style="margin:0;padding:4px 8px;font-size:11px;" onclick="regenPkiKeys()">Новая пара ключей</button>
        </div>
      </div>
    </div>
    <div class="card">
      <h4>Радиомодуль LoRa <span class="qbtn" onclick="showHelp('lora')">?</span></h4>
      <label title="Базовая частота региона (RU: 869.075 МГц) и точная подстройка сдвига кварца в кГц">Частота (МГц) / Сдвиг кварца (кГц)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" step="0.001" id="loraFreq" placeholder="869.075" title="Частота канала в МГц (для РФ LongFast: 869.075)">
        <input type="number" step="0.5" id="loraFreqOffset" style="width:95px;" placeholder="0.0" title="Калибровка кварца в кГц (если FreqErr стабильно уходит в + или -)">
      </div>
      <label title="0 = прямая частота выше; 1..104 = расчёт по номеру слота Meshtastic; Hop Limit = макс. число прыжков пакета">Слот канала (0 = прямая) / Hop Limit</label>
      <div style="display:flex;gap:4px;">
        <input type="number" min="0" max="104" id="loraChanNum" title="Номер частотного слота (0 = использовать точную частоту без сдвига)">
        <input type="number" min="1" max="7" id="loraHopLimit" title="Максимальное число ретрансляций пакета (3 = стандарт, 7 = максимум)">
      </div>
      <label title="Профиль скорости и дальности эфира. Должен совпадать со всеми нодами сети">Пресет модема (Modem Preset)</label>
      <select id="loraModemPreset" title="LongFast — стандартный пресет Meshtastic (SF11, BW 250 кГц, CR 4/5)">
        <option value="0">LongFast (SF11 / BW250 / CR 4/5)</option>
        <option value="1">LongSlow (SF12 / BW125 / CR 4/8)</option>
        <option value="2">LongModerate (SF11 / BW125 / CR 4/8)</option>
        <option value="3">MediumFast (SF9 / BW250 / CR 4/5)</option>
        <option value="4">ShortFast (SF7 / BW250 / CR 4/5)</option>
        <option value="5">MediumSlow (SF10 / BW125 / CR 4/5)</option>
        <option value="6">ShortSlow (SF8 / BW250 / CR 4/5)</option>
        <option value="7">ShortTurbo (SF7 / BW500 / CR 4/5)</option>
      </select>
      <label class="chk" title="Включить ручной выбор полосы (BW), фактора расширения (SF) и кодирования (CR)"><input type="checkbox" id="loraCustomModem"> Ручные BW / SF / CR</label>
      <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;">
        <select id="loraBw" title="Полоса пропускания канала (кГц)"><option value="125">BW 125</option><option value="250">BW 250</option><option value="500">BW 500</option></select>
        <select id="loraSf" title="Spreading Factor: выше значение = больше дальность, ниже скорость"><option value="7">SF 7</option><option value="8">SF 8</option><option value="9">SF 9</option><option value="10">SF 10</option><option value="11">SF 11</option><option value="12">SF 12</option></select>
        <select id="loraCr" title="Coding Rate: избыточность коррекции ошибок"><option value="5">CR 4/5</option><option value="6">CR 4/6</option><option value="7">CR 4/7</option><option value="8">CR 4/8</option></select>
      </div>
      <label title="Мощность передатчика (1..22 дБм), напряжение опорного кварца TCXO и стабилизатор ядра SX1262">TX (дБм) / TCXO (В) / Ядро</label>
      <div style="display:grid;grid-template-columns:54px 1.25fr 1fr;gap:4px;">
        <input type="number" min="1" max="22" id="loraTxPower" title="Мощность передачи SX1262 в дБм (1..22; для стола 1-2, для улицы 20)">
        <select id="loraTcxo" title="Питание термокомпенсированного кварца (Heltec V3/V4 = 1.8V)"><option value="1">1.8V</option><option value="2">2.4V</option><option value="3">3.0V</option><option value="4">3.3V</option><option value="0">ОТКЛ</option></select>
        <select id="loraUseLdo" title="LDO — чище приём и меньше шумов (рекомендуется для V4); DC-DC — экономия батареи"><option value="0">DC-DC</option><option value="1">LDO</option></select>
      </div>
      <div style="display:grid;grid-template-columns:1fr 1fr;gap:4px;margin-top:6px;">
        <select id="loraRxBoost" title="Внутренний предусилитель SX1262 (+3 дБ). ОТКЛ — без перегруза; ВКЛ — для улицы; Авто — по RSSI"><option value="0">RX Boost: ОТКЛ</option><option value="1">RX Boost: ВКЛ</option><option value="2">RX Boost: Авто</option></select>
        <select id="loraLdro" title="Оптимизация длинных символов: для LongFast (SF11/BW250) держать ОТКЛ; ВКЛ — только для SF12/BW125"><option value="1">LDRO: ОТКЛ</option><option value="2">LDRO: ВКЛ</option><option value="0">LDRO: Авто</option></select>
      </div>
      <label title="Назначение ног шины SPI радиочипа SX1262 (0 = не используется)">Пины SPI SX1262 (CS, DIO1, RST, BUSY, SCK, MISO, MOSI)</label>
      <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;">
        <input type="number" id="loraCsPin" title="CS (Chip Select) — Heltec V3/V4: 8"><input type="number" id="loraDio1Pin" title="DIO1 (Прерывание IRQ) — Heltec V3/V4: 14">
        <input type="number" id="loraRstPin" title="RST (Сброс чипа) — Heltec V3/V4: 12"><input type="number" id="loraBusyPin" title="BUSY (Готовность чипа) — Heltec V3/V4: 13">
        <input type="number" id="loraSckPin" title="SCK (Тактирование SPI) — Heltec V3/V4: 9"><input type="number" id="loraMisoPin" title="MISO (Данные от чипа) — Heltec V3/V4: 11">
        <input type="number" id="loraMosiPin" title="MOSI (Данные в чип) — Heltec V3/V4: 10">
      </div>
      <label title="Управление внешним усилителем (FEM) и питанием периферии VEXT (0 = нет на плате)">Пины усилителя FEM (PWR, CSD, RX_EN, TX_EN) / VEXT</label>
      <div style="display:grid;grid-template-columns:repeat(5,1fr);gap:4px;">
        <input type="number" id="loraFemPwrPin" title="FEM PWR (Питание усилителя) — Heltec V4: 7, V3/DIY: 0"><input type="number" id="loraFemCsdPin" title="FEM CSD (Включение чипа усилителя) — Heltec V4: 2, V3/DIY: 0">
        <input type="number" id="loraFemRxPin" title="FEM RX_EN (Внешний МШУ приёма +21дБ) — Heltec V4.3: 5, V3/DIY: 0"><input type="number" id="loraFemTxPin" title="FEM TX_EN (Ключ передачи, только для 2-пиновых FEM, на V4.3 = 0)">
        <input type="number" id="loraVextPin" title="VEXT (Питание радио/экрана, активный LOW) — Heltec V4: 36, V3: 21">
      </div>
    </div>
    <div class="card">
      <h4>Транспорт MQTT (Одновременно с LoRa)</h4>
      <label class="chk" title="Подключение к брокеру MQTT для приёма и передачи пакетов сети через интернет"><input type="checkbox" id="mqttEnabled"> Включить MQTT клиент</label>
      <label class="chk" title="Двусторонний шлюз: пересылать принятые по радио LoRa пакеты в MQTT и наоборот"><input type="checkbox" id="mqttBridgeLora"> Мост LoRa ↔ MQTT (обмен пакетами)</label>
      <label title="Адрес брокера: mqtt.onemesh.ru (РФ/СНГ: https://onemesh.ru) или mqtt.meshtastic.org (https://meshtastic.org)">Сервер MQTT</label>
      <input type="text" id="mqttServer" placeholder="mqtt.onemesh.ru" title="ONEmesh: mqtt.onemesh.ru (https://onemesh.ru) | Официальный: mqtt.meshtastic.org (https://meshtastic.org)">
      <label title="Порт TCP брокера без шифрования (стандарт: 1883)">Порт</label>
      <input type="number" id="mqttPort" placeholder="1883" title="Стандартный порт MQTT: 1883">
      <label title="Учётные данные ONEmesh / Meshtastic: 1) meshdev / large4cats  2) onemesh / onemesh  3) свой логин/пароль (см. https://onemesh.ru)">Пользователь / Пароль</label>
      <div style="display:flex;gap:4px;">
        <input type="text" id="mqttUser" placeholder="meshdev" title="Логины ONEmesh/Meshtastic: 1) meshdev  2) onemesh  3) локальный логин">
        <input type="text" id="mqttPass" placeholder="large4cats" title="Пароли ONEmesh/Meshtastic: 1) large4cats  2) onemesh  3) свой пароль">
      </div>
      <label title="Корневой топик региона (например msh/RU/MSK/#). Коды регионов РФ и СНГ: https://onemesh.ru">Топик подписки</label>
      <input type="text" id="mqttTopic" placeholder="msh/RU/###/#" title="Пример: msh/RU/MSK/# или msh/RU/# (список кодов регионов на https://onemesh.ru)">
    </div>
  </div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>
<div class="panel" id="p2">
  <div class="grid">
    <div class="card">
      <h4>Локальные метеодатчики (0 = выкл) <span class="qbtn" onclick="showHelp('pins')">?</span></h4>
      <label>Шина I2C: SDA / SCL (0 = выкл) <span class="qbtn" onclick="showHelp('i2c')">?</span></label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="sensorSdaPin" placeholder="SDA (17)">
        <input type="number" id="sensorSclPin" placeholder="SCL (18)">
      </div>
      <label>Давление (I2C) / Влажность (I2C)</label>
      <div style="display:flex;gap:4px;">
        <select id="sensorBaroModel"><option value="0">Давл: Выкл</option><option value="1">BME280</option><option value="2">BMP280</option></select>
        <select id="sensorHumModel"><option value="0">Влажн: Выкл</option><option value="1">AHT10</option><option value="2">AHT20</option><option value="3">SHT31</option></select>
      </div>
      <label>Улица 1-Wire DS18B20 (Пин, 0=выкл) / Корр. °C</label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="sensorDs18Pin" placeholder="Пин (0)">
        <input type="number" step="0.1" id="tempOffset" placeholder="0.0">
      </div>
      <label>Освещённость (Свет) / ADC Пин</label>
      <div style="display:flex;gap:4px;">
        <select id="sensorLightModel"><option value="0">Свет: Выкл</option><option value="1">BH1750 (I2C)</option><option value="2">Аналог ADC</option></select>
        <input type="number" id="sensorLightPin" style="width:75px;" placeholder="Пин 0">
      </div>
      <label>Ветер (Пурга) / Пин (0=выкл)</label>
      <div style="display:flex;gap:4px;">
        <select id="sensorWindModel"><option value="0">Ветер: Выкл</option><option value="1">Импульс (Геркон)</option><option value="2">Аналог 0-3.3В</option></select>
        <input type="number" id="sensorWindPin" style="width:75px;" placeholder="Пин 0">
      </div>
      <label>Уровень жидкости (Жижа)</label>
      <select id="sensorLiqModel"><option value="0">Уровень: Выкл</option><option value="1">Ультразвук (Trig / Echo)</option><option value="2">Поплавок / XKC-Y25</option><option value="3">Аналог (ADC)</option></select>
      <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;margin-top:4px;">
        <input type="number" id="sensorLiqPin1" placeholder="Пин1"><input type="number" id="sensorLiqPin2" placeholder="Echo"><input type="number" id="tankEmptyCm" placeholder="100см">
      </div>
      <label>Зона установки датчиков (подпись на слайде погоды)</label>
      <select id="weatherZone"><option value="0">Дом</option><option value="1">Улица</option><option value="2">Внутри</option><option value="3">Снаружи</option></select>
    </div>
    <div class="card">
      <h4>Модуль GPS и Координаты <span class="qbtn" onclick="showHelp('gps')">?</span></h4>
      <label class="chk"><input type="checkbox" id="gpsEnabled"> Включить GPS приёмник</label>
      <label>Пин питания GNSS / RX / TX (0 = выкл)</label>
      <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;">
        <input type="number" id="gpsPwrPin" placeholder="PWR(34)"><input type="number" id="gpsRxPin" placeholder="RX(42)"><input type="number" id="gpsTxPin" placeholder="TX(41)">
      </div>
      <label>Источник координат</label>
      <select id="coordSource"><option value="0">Авто от спутников GPS</option><option value="1">Из браузера телефона</option><option value="2">Фиксированные вручную</option></select>
      <div style="display:flex;gap:4px;margin-top:4px;">
        <input type="number" step="0.00000001" id="fixedLat" placeholder="Широта">
        <input type="number" step="0.00000001" id="fixedLon" placeholder="Долгота">
        <input type="number" step="1" id="fixedAlt" placeholder="Высота, м" style="width:95px;">
     </div>
      <button class="sec" type="button" onclick="getPhoneGeo()">Взять координаты из телефона</button>
      <div style="border-top:1px solid #334155;margin-top:8px;padding-top:6px;">
        <label>Компас (Магнитометр I2C) / Поворот платы (°)</label>
        <div style="display:flex;gap:4px;">
          <select id="compassModel"><option value="0">Выкл (GPS-курс в движ.)</option><option value="1">QMC5883L (0x0D)</option><option value="2">HMC5883L (0x1E)</option><option value="3">BMM150 (0x10)</option></select>
          <input type="number" id="magMountOffset" style="width:85px;" placeholder="0°" title="Механическая поправка установки датчика в корпусе (-180..+180°)">
        </div>
        <label>Магнитное склонение местности (°) <span class="qbtn" onclick="openMagModal()">?</span></label>
        <div style="display:flex;gap:4px;">
          <input type="number" step="0.1" id="magDeclination" placeholder="0.0">
          <button type="button" class="ok" style="margin:2px 0 0 0;padding:4px 8px;white-space:nowrap;" onclick="autoCalcMag()">Авто по коорд.</button>
        </div>
      </div>
    </div>
  </div>
  <div class="card" style="margin-top:10px;">
    <h4>Внешние датчики и узлы (LoRa / MQTT / IP / BLE)
      <button class="ok" style="margin:0 0 0 8px;padding:4px 10px;" onclick="apiCmd('/api/scan_nodes')">Поиск нод</button>
      <button class="sec" style="margin:0 0 0 4px;padding:4px 10px;" onclick="openGeoMap()">Карта нод</button>
      <button class="sec" style="margin:0 0 0 4px;padding:4px 10px;" onclick="openRadarModal()">Радар (Поиск маяка)</button>
    </h4>
    <div style="display:flex;gap:6px;margin:6px 0;">
      <input type="text" id="man_id" placeholder="ID ноды (!a1b2c374) или MAC">
      <input type="text" id="man_name" placeholder="Имя или IP" maxlength="16" style="width:130px;">
      <button class="sec" style="margin:0;" onclick="addNodeManual()">+ Добавить</button>
    </div>
    <table>
      <thead><tr><th>Слайд</th><th>Длинное имя / Alias</th><th>Короткое имя</th><th>ID / MAC</th><th>Канал</th><th>Показания</th><th>RSSI / С/Ш</th><th>Был</th><th>Инфо</th><th>Примечание</th></tr></thead>
      <tbody id="nodes_tbl"></tbody>
    </table>
  </div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>
<div class="panel" id="p3">
  <div class="grid">
    <div class="card">
      <h4>OLED, Яркость и Ночной режим</h4>
      <label class="chk"><input type="checkbox" id="internalOledEnabled"> Включить встроенный OLED</label>
      <label class="chk"><input type="checkbox" id="internalOledMirror"> Дублировать внешний экран</label>
      <label id="lbl_br_int">Яркость OLED (200 / 78%)</label>
      <input type="range" min="1" max="255" id="internalOledBrightness" oninput="setBrightLive()">
      <label id="lbl_br_led">Яркость LED (Норма 60% / Ошибка 88%)</label>
      <div style="display:flex;gap:6px;">
        <input type="range" min="5" max="100" id="ledNormPct" title="Норма (по умолч. 60%)" oninput="setBrightLive()">
        <input type="range" min="10" max="100" id="ledErrPct" title="Ошибка (по умолч. 88%)" oninput="setBrightLive()">
      </div>
      <label id="lbl_br_nt">Ночная яркость экранов и LED (35%, с 23:00 до 06:00)</label>
      <input type="range" min="5" max="100" id="nightDimPct" oninput="setBrightLive()">
    </div>
    <div class="card">
      <h4>Внешний дисплей / Видео-мост</h4>
      <label>Шина подключения</label>
      <select id="extDispBus"><option value="0">0 - Отключен</option><option value="1">1 - I2C (OLED)</option><option value="2">2 - SPI (TFT / OLED)</option><option value="3">3 - UART-Bridge</option></select>
      <label>Чип дисплея</label>
      <select id="extDispChip"><option value="0">SSD1306</option><option value="1">SH1106 1.3"</option><option value="2">ST7789 TFT</option><option value="3">ST7735 TFT</option><option value="4">Другой</option></select>
      <label>Матрица (Ш x В) / Зум (%) / Яркость</label>
      <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;"><input type="number" id="extDispW"><input type="number" id="extDispH"><input type="number" id="tftZoomPct" min="30" max="200" placeholder="100%" oninput="liveCrop()"></div>
      <label title="0 = во всю матрицу. При изменении на 30 сек загорается белая рамка">Окно кадрирования (Сдвиг X, Y / Ширина, Высота)</label>
      <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;">
        <input type="number" id="tftCropX" placeholder="X" oninput="liveCrop()"><input type="number" id="tftCropY" placeholder="Y" oninput="liveCrop()">
        <input type="number" id="tftCropW" placeholder="Ш" oninput="liveCrop()"><input type="number" id="tftCropH" placeholder="В" oninput="liveCrop()">
      </div>
      <label>Режим скрытого 0.96" OLED (2x кнопка Лаунчера = разбудить на 30с)</label>
      <select id="intOledSleepMode"><option value="0">OLED: Всегда ВКЛ</option><option value="1">OLED: Автосон 30с</option><option value="2">OLED: ВЫКЛ</option></select>
      <label id="lbl_br_ext">Яркость внешнего экрана (220 / 86%)</label>
      <input type="range" min="1" max="255" id="extDispBrightness" oninput="setBrightLive()">
      <label>Пины (MOSI/SDA, SCLK/SCL, CS, DC, RST, BL)</label>
      <div style="display:grid;grid-template-columns:repeat(3,1fr);gap:4px;">
        <input type="number" id="extDispSdaMosi"><input type="number" id="extDispSclSclk"><input type="number" id="extDispCs">
        <input type="number" id="extDispDc"><input type="number" id="extDispRst"><input type="number" id="extDispBl">
      </div>
    </div>
    <div class="card">
      <h4>Карусель слайдов и Кнопка</h4>
      <label>Время показа слайда (0 = рандом 3..15 сек)</label>
      <input type="number" id="carouselSec">
      <label title="Нажмите (?) для просмотра полной таблицы 1..10 кликов и меню долгого нажатия">Пин кнопки (0 = PRG, 255 = выкл) <span class="qbtn" onclick="showHelp('btn')">?</span></label>
      <div style="display:flex;gap:6px;align-items:center;">
        <input type="number" id="btnPin" style="width:85px;" title="GPIO кнопки управления (Heltec V3/V4 = 0)">
        <label class="chk" style="margin:0;" title="Авто (А) = слайды меняются по таймеру; Ручной (Р) = переключение только кнопкой"><input type="checkbox" id="manualCarousel" onchange="window.userEditedForm=true;fetch('/api/manual_mode?v='+(this.checked?'1':'0'))"> Ручной режим (Р)</label>
      </div>
      <label class="chk"><input type="checkbox" id="faceScreenEnabled"> Слайд 1: Живой маскот (сон 21-05)</label>
      <label class="chk"><input type="checkbox" id="statusScreenEnabled"> Слайд Джарвиса (рандом + диагн.)</label>
      <label class="chk"><input type="checkbox" id="clockScreenEnabled"> Слайд 2: Крупные часы + дата</label>
      <label class="chk"><input type="checkbox" id="ntpScreenEnabled"> Слайд 3: NTP-часы (GPS / NET)</label>
      <label class="chk"><input type="checkbox" id="analogClockScreenEnabled"> Слайд Аналоговых часов (со стрелками)</label>
      <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;margin-top:2px;">
        <select id="analogShape" title="Форма циферблата"><option value="0">Круглый</option><option value="1">Квадратный</option></select>
        <select id="analogBoxPos" title="Размещение левого и правого окошек"><option value="0">Внутри круга</option><option value="1">Снаружи (бока)</option></select>
        <label class="chk" style="margin:0;font-size:11.5px;"><input type="checkbox" id="analogSecHand"> Секундная (TFT)</label>
      </div>
      <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:3px;margin-top:3px;">
        <select id="analogTopFmt" title="Верхнее окошко"><option value="0">В:Выкл</option><option value="1">В:ДД.ММ.ГГ|ДН</option><option value="2">В:МММ'ГГ</option><option value="3">В:ДД|ДН</option><option value="4">В:ДН|ДД</option><option value="5">В:МММ</option><option value="6">В:ГГГГ</option><option value="7">В:ДД</option><option value="8">В:ДН</option></select>
        <select id="analogBotFmt" title="Нижнее окошко"><option value="0">Н:Выкл</option><option value="1">Н:ДД.ММ.ГГ|ДН</option><option value="2">Н:МММ'ГГ</option><option value="3">Н:ДД|ДН</option><option value="4">Н:ДН|ДД</option><option value="5">Н:МММ</option><option value="6">Н:ГГГГ</option><option value="7">Н:ДД</option><option value="8">Н:ДН</option></select>
        <select id="analogLeftFmt" title="Левое окошко (у 9)"><option value="0">Л:Выкл</option><option value="1">Л:ДД.ММ.ГГ|ДН</option><option value="2">Л:МММ'ГГ</option><option value="3">Л:ДД|ДН</option><option value="4">Л:ДН|ДД</option><option value="5">Л:МММ</option><option value="6">Л:ГГГГ</option><option value="7">Л:ДД</option><option value="8">Л:ДН</option></select>
        <select id="analogRightFmt" title="Правое окошко (у 3)"><option value="0">П:Выкл</option><option value="1">П:ДД.ММ.ГГ|ДН</option><option value="2">П:МММ'ГГ</option><option value="3">П:ДД|ДН</option><option value="4">П:ДН|ДД</option><option value="5">П:МММ</option><option value="6">П:ГГГГ</option><option value="7">П:ДД</option><option value="8">П:ДН</option></select>
      </div>
      <label class="chk"><input type="checkbox" id="matrixStatusScreenEnabled"> Слайд Матрицы пиктограмм 3×4</label>
      <label class="chk"><input type="checkbox" id="mapScreenEnabled"> Слайд Карты местности (захват области)</label>
      <div style="display:flex;gap:6px;align-items:center;margin-top:3px;">
        <button type="button" class="sec" style="margin:0;padding:4px 8px;font-size:11.5px;" onclick="openGeoMap(true)">Захватить область на карте</button>
        <canvas id="map_prev_cv" width="96" height="48" style="background:#020617;border:1px solid #38bdf8;border-radius:4px;" title="Предпросмотр захваченной области карты"></canvas>
      </div>
      <label class="chk"><input type="checkbox" id="radarScreenEnabled"> Слайд Радара (Поисковик + Компас)</label>
      <div style="display:flex;gap:4px;margin-top:2px;">
        <select id="radarScaleM" title="Масштаб радара по умолчанию"><option value="100">100 м</option><option value="500">500 м</option><option value="1000">1 км</option><option value="5000">5 км</option><option value="15000">15 км</option></select>
        <select id="radarFilter" title="Фильтр каналов на экране"><option value="0">Все узлы</option><option value="1">Только LoRa</option><option value="2">Только GPS</option></select>
      </div>
      <label class="chk"><input type="checkbox" id="chatScreenEnabled"> Слайд Чата (2xPRG = прочитано)</label>
      <label class="chk"><input type="checkbox" id="calScreenEnabled"> Слайд Календаря (месяц + праздники)</label>
      <label class="chk"><input type="checkbox" id="launcherScreenEnabled"> Слайд-лаунчер 3×3 в карусели</label>
      <label>Кнопка Лаунчера (пин, 0=выкл) / Резистивный тачскрин</label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="launcherBtnPin" style="width:75px;" placeholder="Пин (0)">
        <select id="touchType"><option value="0">Тач: ОТКЛ</option><option value="1">XPT2046 (SPI)</option><option value="2">4-пин (X/Y ADC)</option></select>
        <select id="touchRot" style="width:85px;"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select>
      </div>
      <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;margin-top:4px;">
        <input type="number" id="touchPin1" placeholder="CS / X+"><input type="number" id="touchPin2" placeholder="IRQ / Y+">
        <input type="number" id="touchPin3" placeholder="X-"><input type="number" id="touchPin4" placeholder="Y-">
      </div>
    </div>
  </div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>
<div class="panel" id="p4">
  <div class="card">
    <h4>Шины расширителей (Линия 1 / 2 / 3) и Приводы <span class="qbtn" onclick="showHelp('bus')">?</span></h4>
    <div id="bus_lines_box"></div>
    <div style="display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin-top:8px;padding-top:6px;border-top:1px solid #334155;">
      <button type="button" class="warn" style="margin:0;padding:4px 9px;" onclick="apiCmd('/api/led_test')">Тест всех диодов</button>
      <span style="font-size:12px;color:#94a3b8;">Тест привода (0..180° / %):</span>
      <input type="range" min="0" max="180" value="90" style="width:140px;margin:0;" oninput="fetch('/api/pwm_test?v='+this.value)">
    </div>
    <div id="relays_cfg_box" style="margin-top:8px;max-height:310px;overflow-y:auto;"></div>
  </div>
  <div class="grid" style="margin-top:10px;">
    <div class="card">
      <h4 title="0/255=выкл | 1..48=прямо к ESP32 | 100..131=модуль ШИМ PCA9685 | 200..231=MCP23017">Системные индикаторы и RGB-бар ИИ</h4>
      <div style="display:grid;grid-template-columns:repeat(3,1fr);gap:4px;">
        <div><label>LoRa (100)</label><input type="number" id="ledLoraPin"></div>
        <div><label>MQTT (101)</label><input type="number" id="ledMqttPin"></div>
        <div><label>Wi-Fi (102)</label><input type="number" id="ledWifiPin"></div>
        <div><label>BLE (103)</label><input type="number" id="ledBlePin"></div>
        <div><label>GPS (104)</label><input type="number" id="ledGpsPin"></div>
        <div><label>USB (105)</label><input type="number" id="ledUsbPin"></div>
        <div><label>Заряд (106)</label><input type="number" id="ledChgPin"></div>
        <div><label>АКБ (107)</label><input type="number" id="ledBatPin"></div>
        <div><label>Будил (108)</label><input type="number" id="ledAlarmPin"></div>
        <div><label>Тайм (109)</label><input type="number" id="ledTimerPin"></div>
        <div><label>ИИ (110)</label><input type="number" id="ledAiPin"></div>
        <div><label>NET (111)</label><input type="number" id="ledNetPin"></div>
      </div>
      <label>RGB-бар ИИ: Режим / R (112) / G (113) / B (114)</label>
      <div style="display:grid;grid-template-columns:1.2fr 1fr 1fr 1fr;gap:4px;">
        <select id="rgbMode"><option value="0">Выкл</option><option value="1">Общ -</option><option value="2">Общ +</option></select>
        <input type="number" id="rgbRPin"><input type="number" id="rgbGPin"><input type="number" id="rgbBPin">
      </div>
    </div>
  </div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>
<div class="panel" id="p5">
  <div class="card">
    <h4>Проводник и Память (SRAM / PSRAM / LittleFS / microSD)</h4>
    <div id="fs_stats" style="font-size:12px;color:#38bdf8;margin-bottom:8px;">Загрузка...</div>
    <div style="display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin-bottom:8px;background:#1e293b;padding:6px;border-radius:6px;">
      <select id="fs_drv" style="width:125px;margin:0;" onchange="fsCd('/')"><option value="lfs">LittleFS</option><option value="sd">microSD</option></select>
      <button type="button" class="sec" style="margin:0;padding:5px 9px;" onclick="fsUp()">⬆ Вверх</button>
      <b id="fs_path_lbl" style="color:#f8fafc;font-family:monospace;padding:0 6px;">/</b>
      <button type="button" class="sec" style="margin:0 0 0 auto;padding:5px 9px;" onclick="fsMkdir()">+ Папка</button>
      <button type="button" class="ok" style="margin:0;padding:5px 9px;" onclick="loadFsList()">↻</button>
    </div>
    <div style="display:flex;flex-wrap:wrap;gap:5px;margin-bottom:8px;align-items:center;">
      <input type="file" id="fs_up_file" multiple style="width:210px;padding:3px;margin:0;">
      <button type="button" class="ok" style="margin:0;padding:5px 9px;" onclick="uploadFsFile()">Загрузить</button>
      <button type="button" class="sec fs-act" disabled style="margin:0;padding:5px 9px;" onclick="fsDownloadSel()">Скачать</button>
      <button type="button" class="sec fs-act" disabled style="margin:0;padding:5px 9px;" onclick="fsCopyMove(false)">Копировать</button>
      <button type="button" class="sec fs-act" disabled style="margin:0;padding:5px 9px;" onclick="fsCopyMove(true)">Переместить</button>
      <button type="button" class="sec fs-act" disabled style="margin:0;padding:5px 9px;" onclick="fsRenameSel()">Переименовать</button>
      <button type="button" class="sec fs-act" disabled style="margin:0;padding:5px 9px;" onclick="fsPropsSel()">Свойства</button>
      <button type="button" class="warn fs-act" disabled style="margin:0;padding:5px 9px;" onclick="fsDelSel()">Удалить</button>
    </div>
    <table>
      <thead><tr><th style="width:24px;"><input type="checkbox" onchange="fsToggleAll(this.checked)"></th><th>Имя</th><th>Тип</th><th>Размер</th><th>Действия</th></tr></thead>
      <tbody id="fs_tbl"></tbody>
    </table>
    <pre id="fs_view" style="display:none;max-height:190px;overflow:auto;background:#0f172a;border:1px solid #334155;padding:8px;border-radius:5px;font-size:11px;margin-top:8px;"></pre>
  </div>
</div>
<div class="panel" id="p6">
  <div class="grid">
    <div class="card">
      <h4>Лицо, Питание (USB / Solar / АКБ) и Будильник</h4>
      <label>Режим глаз маскота</label>
      <select id="mascotEmotion"><option value="0">0 - Авто (сон 21-05 с Zzz)</option><option value="1">1 - День</option><option value="2">2 - Прищур</option><option value="3">3 - Ночь</option><option value="4">4 - Строгий</option></select>
      <label>Фраза в облачке (%systemmessage%)</label>
      <input type="text" id="mascotPhrase" maxlength="36">
      <label>Профиль АКБ (табличный расчёт %)</label>
      <select id="batProfile" onchange="if(this.value=='3')document.getElementById('batDivMult').value='5.70';">
        <option value="0">Li-Ion 1S (3.25 – 4.20 В)</option>
        <option value="1">2S LTO Титанат (3.60 – 5.40 В)</option>
        <option value="2">3× Ni-Cd / Ni-MH (3.10 – 4.35 В)</option>
        <option value="3">Lead-Acid 12V ИБП (10.8 – 14.4 В)</option>
        <option value="4">Ручной (Vmin / Vmax)</option>
      </select>
      <label>Питание: USB пин / АКБ ADC / Коэф. делителя</label>
      <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;">
        <input type="number" id="usbDetectPin" title="USB 5V пин (0=по АКБ)"><input type="number" id="batAdcPin" title="АКБ ADC (V4=1)"><input type="number" step="0.01" id="batDivMult" title="Делитель (V4=4.9, 12V=5.70)">
      </div>
      <label>Солнечная панель: Solar ADC пин / Макс. напр. (В)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="solarAdcPin" placeholder="Пин (0=выкл)"><input type="number" step="0.1" id="solarMaxV" placeholder="6.0">
      </div>
      <label class="chk"><input type="checkbox" id="extBatEnabled"> Контроль внешней АКБ (ЭкстБат)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" id="extBatAdcPin" placeholder="ADC пин" title="Пин АЦП внешнего аккумулятора (например 2 или 3)">
        <input type="number" step="0.01" id="extBatDivMult" placeholder="5.70" title="Коэф. делителя (для 12В АКБ и делителя 47кОм/10кОм = 5.70)">
      </div>
      <label>Звук I2S MAX98357A (BCLK / LRC / DIN / Громк.%)</label>
      <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;">
        <input type="number" id="i2sBclkPin" placeholder="38"><input type="number" id="i2sLrcPin" placeholder="39"><input type="number" id="i2sDinPin" placeholder="40"><input type="number" id="audioVolPct" placeholder="75%">
      </div>
      <label class="chk"><input type="checkbox" id="alarmEnabled"> Будильник (Час / Мин / Текст / Пищалка)</label>
      <div style="display:flex;gap:4px;"><input type="number" id="alarmHour" style="width:55px;"><input type="number" id="alarmMin" style="width:55px;"><input type="text" id="alarmText"><input type="number" id="buzzerPin" style="width:55px;"></div>
      <div style="display:flex;gap:6px;flex-wrap:wrap;margin-top:4px;font-size:11px;">
        <label class="chk" style="margin:0;"><input type="checkbox" id="ad0">ПН</label>
        <label class="chk" style="margin:0;"><input type="checkbox" id="ad1">ВТ</label>
        <label class="chk" style="margin:0;"><input type="checkbox" id="ad2">СР</label>
        <label class="chk" style="margin:0;"><input type="checkbox" id="ad3">ЧТ</label>
        <label class="chk" style="margin:0;"><input type="checkbox" id="ad4">ПТ</label>
        <label class="chk" style="margin:0;color:#f87171;"><input type="checkbox" id="ad5">СБ</label>
        <label class="chk" style="margin:0;color:#f87171;"><input type="checkbox" id="ad6">ВС</label>
      </div>
      <label>Таймер (Часы / Мин / Сек до 9999)</label>
      <div style="display:flex;gap:4px;margin-top:2px;">
        <input type="number" id="tmr_h" min="0" max="99" value="0" placeholder="Ч" title="Часы" oninput="if(+this.value>0&&+document.getElementById('tmr_s').value>59)document.getElementById('tmr_s').value=0;">
        <input type="number" id="tmr_m" min="0" max="59" value="5" placeholder="М" title="Минуты" oninput="if(+this.value>0&&+document.getElementById('tmr_s').value>59)document.getElementById('tmr_s').value=0;">
        <input type="number" id="tmr_s" min="0" max="9999" value="0" placeholder="С" title="Секунды (до 9999)" oninput="if(+this.value>59){document.getElementById('tmr_h').value=0;document.getElementById('tmr_m').value=0;}">
        <button class="ok" style="margin:0;padding:6px 10px;" onclick="apiCmd('/api/timer?sec='+((+document.getElementById('tmr_h').value||0)*3600+(+document.getElementById('tmr_m').value||0)*60+(+document.getElementById('tmr_s').value||0)))">Старт</button>
        <button class="sec" style="margin:0;padding:6px 10px;" onclick="apiCmd('/api/timer?sec=0')">Стоп</button>
      </div>

    </div>
    <div class="card">
      <h4>Шлюз ИИ (ПК / KoboldCpp) и Сеть</h4>
      <label class="chk" title="Включить обмен запросами и ответами с нейросетью на ПК в локальной сети"><input type="checkbox" id="aiGatewayEnabled"> Включить связь с ПК</label>
      <label class="chk" title="Передавать принятые текстовые сообщения из радиоэфира LoRa на голосовой синтезатор ПК"><input type="checkbox" id="forwardLoraToVoice"> Озвучивать входящие LoRa на ПК</label>
      <label title="Локальный IP-адрес ПК с запущенным ИИ и имя ассистента на экране часов">IP компьютера / Имя ИИ (%AIname%)</label>
      <div style="display:flex;gap:4px;"><input type="text" id="pcHostIp" placeholder="192.168.1.100" title="Локальный IP компьютера в сети Wi-Fi"><input type="text" id="aiName" maxlength="16" placeholder="Джарвис" title="Имя ИИ-ассистента на слайдах и в чате"></div>
      <label title="Порт API нейросети KoboldCpp (по умолч. 5001) и порт голосового моста (по умолч. 5050)">Порты (KoboldCpp / Голосовой мост)</label>
      <div style="display:flex;gap:4px;"><input type="number" id="koboldPort" placeholder="5001" title="Порт API KoboldCpp (стандарт: 5001)"><input type="number" id="bridgePort" placeholder="5050" title="Порт локального Python-моста озвучки (стандарт: 5050)"></div>
      <label title="Быстрые реле 1 и 2 для управления с главного экрана и из меню часов (0 = выкл)">Реле 1 (Пин / Имя) и Реле 2 (Пин / Имя)</label>
      <div style="display:flex;gap:4px;"><input type="number" id="relay1Pin" style="width:55px;" placeholder="0" title="GPIO пин Реле 1 (0 = выкл)"><input type="text" id="relay1Name" placeholder="Свет" title="Название Реле 1"><input type="number" id="relay2Pin" style="width:55px;" placeholder="0" title="GPIO пин Реле 2 (0 = выкл)"><input type="text" id="relay2Name" placeholder="Реле 2" title="Название Реле 2"></div>
      <label title="Настройка дальности Wi-Fi и выбор режима модуля 2.4 ГГц">Мощность Wi-Fi / Канал 2.4 ГГц <span class="qbtn" onclick="showHelp('wifi')">?</span></label>
      <div style="display:flex;gap:4px;">
        <select id="wifiTxPower" title="8.5-11 дБм — для квартиры (не глушит приём LoRa); 19.5 дБм — максимум через стены"><option value="0">19.5 дБм</option><option value="1">15 дБм</option><option value="2">11 дБм</option><option value="3">8.5 дБм</option></select>
        <select id="radio24Mode" title="0 = Wi-Fi; 1 = BLE-пульт (без Wi-Fi); 2 = Полное отключение 2.4 ГГц (чистый LoRa без наводок)"><option value="0">0 - Wi-Fi</option><option value="1">1 - BLE</option><option value="2">2 - ВЫКЛ (LoRa)</option></select>
      </div>
      <div style="display:flex;gap:6px;align-items:center;margin-top:6px;">
        <label class="chk" style="margin:0;" title="Принудительный протокол 802.11b (1-2 Мбит/с): повышает чувствительность приёмника на +8..10 дБ"><input type="checkbox" id="wifiLongRange"> 802.11b (Дальний)</label>
        <button type="button" class="sec" style="margin:0 0 0 auto;padding:5px 10px;" onclick="openWifiModal()">Wi-Fi сети / WPS</button>
      </div>
      <button type="button" class="ok" style="width:100%;" onclick="window.open('/ble_pult.html','_blank')">Скачать оффлайн BLE-пульт (.html)</button>
      <label class="chk" title="Открытая точка доступа для гостей (отправка сообщений в эфир с регистрацией номера РФ)"><input type="checkbox" id="guestPortalEnabled"> Гостевой доступ (AP + Captive Portal)</label>
      <div style="display:grid;grid-template-columns:1.2fr 1fr 65px;gap:4px;margin-top:4px;">
        <input type="text" id="apSsid" placeholder="Meshtastic-Region" title="Имя гостевой сети латиницей (например: Meshtastic-Region или Meshtastic-Street)">
        <input type="password" id="adminKey" placeholder="Кодовая фраза" title="Секретная фраза для разблокировки админки по LoRa">
        <input type="number" id="adminRssiMin" placeholder="-55" title="Минимальный RSSI в дБм для открытия админки рядом со шлюзом">
      </div>
      <label title="Имя и пароль домашней сети Wi-Fi">SSID / Пароль Wi-Fi</label>
      <div style="display:flex;gap:4px;"><input type="text" id="wifiSsid" placeholder="Имя сети Wi-Fi" title="SSID роутера"><input type="password" id="wifiPass" placeholder="Пароль Wi-Fi" title="Пароль от сети Wi-Fi"></div>
      <label title="Список NTP-серверов через запятую (при недоступности одного берётся следующий) и сдвиг часового пояса в часах от UTC">Пул NTP (через запятую) / Часовой пояс (UTC ±ч)</label>
      <div style="display:flex;gap:4px;margin-top:2px;"><input type="text" id="ntpPool" placeholder="ru.pool.ntp.org, ntp.ix.ru, pool.ntp.org" title="Серверы точного времени через запятую — при сбое одного опрашивается следующий"><input type="number" step="0.5" min="-12" max="14" id="gmtOffsetSec" style="width:90px;" placeholder="+3" title="Сдвиг часового пояса от Гринвича в часах (например: +3 Москва, +5 Екатеринбург, 0 UTC)"></div>
      <div style="display:flex;gap:8px;"><label class="chk" title="Раздавать точное время по локальной сети как UDP NTP-сервер"><input type="checkbox" id="ntpServerEnabled"> NTP-сервер</label><label class="chk" title="Переключить единицы измерения на °F, inHg и футы"><input type="checkbox" id="imperialUnits"> °F/inHg</label></div>
    </div>
  </div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>
<div class="panel" id="p7">
  <div style="background:#451a03;border:1px solid #f59e0b;color:#fde68a;padding:8px 12px;border-radius:6px;margin-bottom:10px;display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:6px;">
    <b>⚠️ МОДУЛЬ «АВТО / БК» — В РАЗРАБОТКЕ (Настройка пинов из вкладки «Реле и LED»)</b>
    <div style="display:flex;gap:6px;align-items:center;">
      <select id="car_powerType" style="width:115px;margin:0;" title="Тип силовой установки: ДВС (бензин/дизель) или Электромобиль (EV-мозг)" onchange="toggleEvMode(this.value)"><option value="0" title="Двигатель внутреннего сгорания">ДВС</option><option value="1" title="Полностью электрическая тяга">EV-Мозг</option></select>
      <span class="qbtn" onclick="showHelp('bus')" title="Справка по пинам и расширителям">?</span>
    </div>
  </div>
  <div id="car_cards_box" class="grid"></div>
  <button onclick="saveAll()">Сохранить и Перезагрузить</button>
</div>
<div id="traf_modal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.85);z-index:999;align-items:center;justify-content:center;padding:12px;">
  <div style="background:#1e293b;border:1px solid #334155;border-radius:10px;width:100%;max-width:740px;padding:14px;">
    <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:10px;">
      <b>Лог радиоэфира LoRa (RX / TX)</b>
      <div><button class="sec" onclick="fetch('/api/clear_log')">Очистить</button><button class="warn" onclick="document.getElementById('traf_modal').style.display='none'">Закрыть</button></div>
    </div>
    <div style="display:grid;grid-template-columns:1fr 1fr;gap:10px;">
      <div><div style="font-size:12px;color:#4ade80;margin-bottom:4px;"><b>Приём (RX)</b></div><div id="rx_log_box" style="height:240px;overflow-y:auto;background:#0f172a;border:1px solid #334155;border-radius:6px;padding:8px;font-family:monospace;font-size:11px;"></div></div>
      <div><div style="font-size:12px;color:#38bdf8;margin-bottom:4px;"><b>Передача (TX)</b></div><div id="tx_log_box" style="height:240px;overflow-y:auto;background:#0f172a;border:1px solid #334155;border-radius:6px;padding:8px;font-family:monospace;font-size:11px;"></div></div>
    </div>
  </div>
</div>
<div id="sys_log_modal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.88);z-index:1000;align-items:center;justify-content:center;padding:12px;">
  <div style="background:#1e293b;border:1px solid #334155;border-radius:10px;width:100%;max-width:780px;padding:14px;">
    <div style="display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:6px;margin-bottom:10px;">
      <b>Системный журнал (Logs)</b>
      <div><button class="ok" style="margin:0;" onclick="loadSysLogs()">Обновить</button><button class="sec" style="margin:0;" onclick="copySysLogs()">Копировать</button><button class="sec" style="margin:0;" onclick="downloadSysLogs()">Скачать .txt</button><button class="sec" style="margin:0;" onclick="fetch('/api/clear_syslogs').then(()=>loadSysLogs())">Очистить</button><button class="warn" style="margin:0;" onclick="document.getElementById('sys_log_modal').style.display='none'">Закрыть</button></div>
    </div>
    <div id="sys_log_view" style="width:100%;height:280px;overflow-y:auto;box-sizing:border-box;background:#0f172a;color:#f8fafc;border:1px solid #334155;border-radius:6px;padding:8px;font-family:monospace;font-size:12.5px;line-height:1.4;"></div>
  </div>
</div>
<div id="wifiModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.88);z-index:1002;align-items:center;justify-content:center;padding:12px;" onclick="this.style.display='none'">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:480px;padding:14px;color:#f8fafc;font-size:13px;" onclick="event.stopPropagation()">
    <h4 style="margin:0 0 8px;color:#38bdf8;">Управление Wi-Fi сетями и WPS</h4>
    <div style="display:flex;gap:6px;margin-bottom:8px;">
      <button class="ok" style="margin:0;" onclick="scanWifi()">Сканировать эфир</button>
      <button class="warn" style="margin:0;" onclick="startWps()">WPS (Кнопка роутера)</button>
    </div>
    <div id="wps_box" style="background:#0f172a;border:1px solid #334155;padding:7px;border-radius:5px;margin-bottom:8px;font-size:12px;color:#7dd3fc;">Статус WPS: готов</div>
    <div style="max-height:150px;overflow-y:auto;background:#0f172a;border:1px solid #334155;border-radius:5px;padding:6px;margin-bottom:8px;" id="wf_scan_box">Нажмите «Сканировать эфир»...</div>
    <div style="font-size:12px;color:#94a3b8;margin-bottom:4px;">Сохранённые сети (авто-роуминг по сигналу):</div>
    <div style="max-height:110px;overflow-y:auto;background:#0f172a;border:1px solid #334155;border-radius:5px;padding:6px;" id="wf_saved_box"></div>
    <button class="sec" style="margin-top:10px;width:100%;" onclick="document.getElementById('wifiModal').style.display='none'">Закрыть</button>
  </div>
</div>
<div id="nodeInfoModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.88);z-index:1003;align-items:center;justify-content:center;padding:12px;" onclick="this.style.display='none'">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:520px;padding:14px;color:#f8fafc;font-size:13px;" onclick="event.stopPropagation()">
    <h4 style="margin:0 0 8px;color:#38bdf8;">Карточка узла: <span id="ni_title"></span></h4>
    <div id="ni_body" style="background:#0f172a;border:1px solid #334155;border-radius:6px;padding:8px;margin-bottom:8px;line-height:1.45;"></div>
    <div style="display:flex;gap:4px;margin-bottom:6px;">
      <input type="text" id="ni_alias" maxlength="32" placeholder="Отображаемое имя (Alias)">
      <button class="ok" style="margin:0;" onclick="saveNodeAlias()">Сохранить</button>
    </div>
    <div style="display:grid;grid-template-columns:1fr 1fr;gap:4px;margin-bottom:8px;">
      <select id="ni_zone" title="Метка зоны отображения на экране"><option value="0">Без метки</option><option value="1">(дом)</option><option value="2">(улица)</option><option value="3">(внутри)</option><option value="4">(снаружи)</option><option value="5">(внешний)</option></select>
      <select id="ni_bridge" title="Режим трансляции данных"><option value="0">Только локально</option><option value="1">В LoRa (из Wi-Fi/BLE)</option><option value="2">Из LoRa (в Wi-Fi/MQTT)</option><option value="3">Двусторонний (LoRa ↔ Wi-Fi)</option></select>
    </div>
    <div id="ni_q_st" style="font-size:11.5px;color:#fbbf24;margin-bottom:4px;">Запросы в эфир (want_response):</div>
    <div style="display:flex;flex-wrap:wrap;gap:4px;">
      <button class="sec" style="margin:0;padding:4px 8px;" onclick="qNode(1)">Профиль</button>
      <button class="sec" style="margin:0;padding:4px 8px;" onclick="qNode(2)">Геолокация</button>
      <button class="sec" style="margin:0;padding:4px 8px;" onclick="qNode(3)">Маршрут</button>
      <button class="sec" style="margin:0;padding:4px 8px;" onclick="qNode(4)">Окружение</button>
      <button class="sec" style="margin:0;padding:4px 8px;" onclick="qNode(5)">Телеметрия (АКБ)</button>
      <button class="sec" style="margin:0;padding:4px 8px;" onclick="qNode(6)">Соседи</button>
    </div>
    <button class="warn" style="margin-top:10px;width:100%;" onclick="document.getElementById('nodeInfoModal').style.display='none'">Закрыть</button>
  </div>
</div>
<div id="geoMapModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.9);z-index:1004;align-items:center;justify-content:center;padding:12px;">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:820px;padding:12px;">
    <div style="display:flex;flex-wrap:wrap;gap:6px;justify-content:space-between;align-items:center;margin-bottom:8px;">
      <b style="color:#38bdf8;">Карта нод Meshtastic</b>
      <div style="display:flex;flex-wrap:wrap;gap:4px;">
        <button id="btn_cap_map" class="ok" style="margin:0;padding:5px 10px;" onclick="toggleMapCapture()">Захват области для экрана</button>
        <select id="map_prov" style="width:125px;margin:0;" onchange="renderGeoMap()"><option value="osm">OpenStreetMap</option><option value="google">Google</option><option value="yandex">Яндекс</option><option value="topo">OpenTopoMap</option></select>
        <select id="map_layer" style="width:115px;margin:0;" onchange="renderGeoMap()"><option value="m">Схема</option><option value="s">Спутник</option><option value="y">Гибрид</option><option value="p">Карта высот</option></select>
        <button class="warn" style="margin:0;padding:5px 12px;" onclick="document.getElementById('geoMapModal').style.display='none'">Закрыть</button>
      </div>
    </div>
    <div style="position:relative;width:100%;height:380px;">
      <div id="geo_map_box" style="width:100%;height:100%;background:#0f172a;border:1px solid #334155;border-radius:6px;"></div>
      <div id="map_reticle" style="display:none;pointer-events:none;position:absolute;inset:0;z-index:800;align-items:center;justify-content:center;">
        <div style="width:140px;height:140px;border:2px dashed #38bdf8;box-shadow:0 0 0 9999px rgba(15,23,42,.35);position:relative;display:flex;align-items:center;justify-content:center;">
          <div style="width:220px;height:110px;border:2px solid #fbbf24;position:absolute;"></div>
          <span style="font-size:10px;color:#38bdf8;background:rgba(15,23,42,.8);padding:1px 4px;position:absolute;top:2px;left:2px;">TFT □ / OLED ▭</span>
        </div>
      </div>
    </div>
  </div>
</div>
<div id="radarModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.9);z-index:1005;align-items:center;justify-content:center;padding:12px;">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:680px;padding:12px;">
    <div style="display:flex;flex-wrap:wrap;gap:6px;justify-content:space-between;align-items:center;margin-bottom:8px;">
      <b style="color:#38bdf8;">Радар поиска: <span id="rad_info" style="color:#4ade80;">выберите маяк</span></b>
      <div style="display:flex;gap:4px;">
        <select id="rad_scale" style="width:95px;margin:0;" onchange="renderRadar()"><option value="100">100 м</option><option value="500">500 м</option><option value="1000" selected>1 км</option><option value="5000">5 км</option><option value="15000">15 км</option></select>
        <select id="rad_flt" style="width:115px;margin:0;" onchange="renderRadar()"><option value="all">Все узлы</option><option value="LoRa">Только LoRa</option><option value="MQTT">MQTT</option><option value="GPS">GPS (коорд.)</option></select>
       <button class="warn" style="margin:0;padding:5px 12px;" onclick="document.getElementById('radarModal').style.display='none'">Закрыть</button>
      </div>
    </div>
    <div id="radar_box" style="width:100%;height:360px;background:#0f172a;border:1px solid #334155;border-radius:6px;"></div>
  </div>
</div>
<div id="magModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.9);z-index:1006;align-items:center;justify-content:center;padding:12px;" onclick="this.style.display='none'">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:520px;padding:14px;color:#f8fafc;font-size:13px;" onclick="event.stopPropagation()">
    <h4 style="margin:0 0 8px;color:#38bdf8;">Магнитное склонение (выбор региона как в Linux)</h4>
    <div style="display:flex;gap:6px;margin-bottom:8px;">
      <select id="mag_cont" onchange="fillMagCities()"></select>
      <select id="mag_city" onchange="pickMagCity()"></select>
    </div>
    <div style="background:#0f172a;border:1px solid #334155;border-radius:6px;padding:8px;font-size:12px;color:#cbd5e1;line-height:1.45;margin-bottom:8px;">
      <b>Справка:</b> Восточное склонение со знаком <b>«+»</b> (стрелка отклоняется к востоку от истинного Севера), Западное со знаком <b>«−»</b>.<br>
      При движении с Запада на Восток склонение меняется примерно на <b>0.06° каждые 10 км</b> (~0.6° на 100 км).<br>
      <a id="noaa_lnk" href="#" target="_blank" style="color:#38bdf8;">Открыть официальный онлайн-калькулятор NOAA WMM →</a>
    </div>
    <button class="warn" style="margin:0;width:100%;" onclick="document.getElementById('magModal').style.display='none'">Закрыть</button>
  </div>
</div>
<div id="help_modal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.88);z-index:1001;align-items:center;justify-content:center;padding:12px;">
  <div style="background:#1e293b;border:1px solid #334155;border-radius:10px;width:100%;max-width:680px;padding:14px;">
    <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;"><b style="color:#38bdf8;">Справочник</b><button class="warn" style="margin:0;" onclick="document.getElementById('help_modal').style.display='none'">Закрыть</button></div>
    <div id="help_body" style="max-height:290px;overflow-y:auto;background:#0f172a;border:1px solid #334155;border-radius:6px;padding:10px;font-size:13px;white-space:pre-line;"></div>
    <div style="display:flex;gap:6px;margin-top:8px;"><input type="text" id="pin_q" value="Heltec WiFi LoRa 32 V4 pinout"><button class="ok" style="margin:0;" onclick="searchPinout('ya')">Яндекс</button><button style="margin:0;" onclick="searchPinout('go')">Google</button></div>
  </div>
</div>
<script>
const fields = [
  'radio24Mode','wifiTxPower','wifiLongRange','manualCarousel','wifiSsid','wifiPass','ntpPool','gmtOffsetSec','ntpServerEnabled','imperialUnits',
  'mascotEmotion','mascotPhrase','buzzerPin','alarmEnabled','alarmHour','alarmMin','alarmText',
  'aiGatewayEnabled','pcHostIp','aiName','koboldPort','bridgePort','forwardLoraToVoice','relay1Pin','relay1Name','relay2Pin','relay2Name',
  'gpsEnabled','gpsPwrPin','gpsRxPin','gpsTxPin','coordSource','fixedLat','fixedLon','fixedAlt',
  'sensorBaroModel','sensorHumModel','sensorLightModel','sensorLightPin','sensorWindModel','sensorWindPin','sensorLiqModel','sensorLiqPin1','sensorLiqPin2','tankEmptyCm','sensorDs18Pin','tempOffset','sensorSdaPin','sensorSclPin',
  'loraEnabled','loraTxEnabled','loraUseLdo','loraFreq','loraFreqOffset','loraChanNum','loraCustomModem','loraModemPreset','loraBw','loraSf','loraCr','loraRole','loraRebroadcast','loraHopLimit','loraBeaconSec','loraPosSec','loraUnlicensed','loraOkToMqtt','loraChanUplink','loraChanDownlink','loraTxPower','loraTcxo','loraRxBoost','loraLdro',
  'loraCsPin','loraDio1Pin','loraRstPin','loraBusyPin','loraSckPin','loraMisoPin','loraMosiPin','loraFemPwrPin','loraFemCsdPin','loraFemRxPin','loraFemTxPin','loraVextPin','nodeShortName','nodeLongName','loraChanName','loraChanPsk','loraPrivKey','loraPubKey','loraAllowLegacyDm',
  'mqttEnabled','mqttServer','mqttPort','mqttUser','mqttPass','mqttTopic','mqttBridgeLora',
  'internalOledEnabled','internalOledMirror','internalOledBrightness','nightDimPct','extDispBus','extDispChip','extDispW','extDispH','extDispBrightness','extDispSdaMosi','extDispSclSclk','extDispCs','extDispDc','extDispRst','extDispBl',
  'btnPin','launcherBtnPin','launcherScreenEnabled','touchType','touchPin1','touchPin2','touchPin3','touchPin4','touchRot','carouselSec','faceScreenEnabled','statusScreenEnabled','clockScreenEnabled','ntpScreenEnabled','chatScreenEnabled','calScreenEnabled',
  'ledLoraPin','ledTimerPin','ledTempPin','ledAlarmPin','ledNet24Pin','ledGpsPin','ledMqttPin','rgbMode','rgbRPin','rgbGPin','rgbBPin',
  'usbDetectPin','solarAdcPin','solarMaxV','batAdcPin','batDivMult','batProfile','ledNormPct','ledErrPct',
  'uiLang','apSsid','guestPortalEnabled','adminKey','adminRssiMin','pca9685Enabled','mcp23017Enabled',
  'ledWifiPin','ledBlePin','ledUsbPin','ledChgPin','ledBatPin','ledAiPin','ledNetPin',
  'tftCropX','tftCropY','tftCropW','tftCropH','tftZoomPct','intOledSleepMode','weatherZone',
  'i2sBclkPin','i2sLrcPin','i2sDinPin','audioVolPct','sdCsPin',
  'analogClockScreenEnabled','analogSecHand','analogShape','analogBoxPos','analogTopFmt','analogBotFmt','analogLeftFmt','analogRightFmt',
  'matrixStatusScreenEnabled','mapScreenEnabled','radarScreenEnabled','radarScaleM','radarFilter',
  'compassModel','magDeclination','magMountOffset','extBatEnabled','extBatAdcPin','extBatDivMult'
];
window.helpDb = {
  bus: '<b>Шины периферии и свободные пины (ESP32-S3 / C3 / Classic):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>I2C-0 (по умолч.):</b> Heltec V3/V4 = <code>SDA 17, SCL 18</code>; S3 Mini/C3 = <code>8, 9</code>; Classic = <code>21, 22</code>. Адреса: <code>PCA9685 (0x40..0x43)</code>, <code>MCP23017 (0x20..0x27)</code>.</li>' +
    '<li><b>SPI-2 (HSPI):</b> занят радиомодулем SX1262 (<code>SCK 9, MISO 11, MOSI 10</code> на Heltec). Не занимать без смены CS!</li>' +
    '<li><b>SPI-1 (FSPI — свободная линия для экранов/расширителей):</b> Heltec V4 = <code>MOSI 45, SCLK 47, CS 48</code>; S3 Mini = <code>35, 36, 37</code>; Classic = <code>13, 14, 15</code>.</li></ul>',
  pins: '<b>Универсальная распиновка GPIO (0 или 255 = выкл):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>Heltec V4 / V3 (ESP32-S3):</b> ADC1: <code>1..7</code>; цифровые: <code>19, 20, 33..35, 37..42, 45..48</code>. Не трогать: <code>26..32</code> (Flash/PSRAM).</li>' +
    '<li><b>ESP32-S3 Mini / SuperMini:</b> свободные: <code>1..21, 33..45</code> (встроенный RGB LED часто на <code>48</code> или <code>21</code>).</li>' +
    '<li><b>ESP32-C3 SuperMini:</b> ADC: <code>0..4</code>; цифровые: <code>5..10, 20, 21</code> (встроенный LED на <code>8</code>). Не трогать: <code>11..17</code> (Flash).</li>' +
    '<li><b>Классический ESP32:</b> лучшие I/O: <code>4, 13, 14, 16..19, 21..23, 25..27, 32, 33</code>. Только вход: <code>34..39</code>.</li></ul>',
  i2c: '<b>Общая шина I2C (OLED + BME280, AHT10/20, SHT31, BH1750):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>Heltec V4 / V3:</b> <code>SDA = 17</code>, <code>SCL = 18</code>.</li>' +
    '<li><b>ESP32-S3 Mini / C3 SuperMini:</b> <code>SDA = 8</code>, <code>SCL = 9</code> (или любые свободные).</li>' +
    '<li><b>Классический ESP32:</b> <code>SDA = 21</code>, <code>SCL = 22</code>.</li></ul>',
  gps: '<b>Модуль GNSS / GPS (UART 9600 бод):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>Heltec V4:</b> <code>PWR = 34</code>, <code>RX = 42</code>, <code>TX = 41</code>.</li>' +
    '<li><b>V3 / S3 Mini / C3 / ESP32:</b> любые 2 свободных UART-пина; при прямом питании 3.3В ставьте <code>PWR = 0</code>.</li></ul>',
  leds: '<b>Индикаторы и RGB:</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>Подключение:</b> резистор <b>220–470 Ом</b> на каждый диод.</li>' +
    '<li><b>Встроенные LED:</b> Heltec V4/V3 = <code>35</code>; C3 SuperMini = <code>8</code>; ESP32 = <code>2</code>.</li>' +
    '<li><b>Яркость:</b> норма <code>ledNormPct</code> (60%), ошибка <code>ledErrPct</code> (88%), ночь (23:00–06:00) <code>nightDimPct</code>.</li></ul>',
  lora: '<b>Радиомодуль SX1262 (SPI) по платам:</b><ul style="margin:6px 0 8px 0;padding-left:18px;">' +
    '<li><b>Heltec V4 / V3:</b> <code>CS=8, DIO1=14, RST=12, BUSY=13, SCK=9, MISO=11, MOSI=10, VEXT=36</code>.</li>' +
    '<li><b>S3 Mini + внешний SX1262:</b> <code>SCK=12, MISO=13, MOSI=11, CS=10, DIO1=4, RST=5, BUSY=6, VEXT=0</code>.</li>' +
    '<li><b>C3 + внешний SX1262:</b> <code>SCK=4, MISO=5, MOSI=6, CS=7, DIO1=3, RST=2, BUSY=10, VEXT=0</code>.</li>' +
    '<li><b>ESP32 + внешний SX1262:</b> <code>SCK=18, MISO=19, MOSI=23, CS=5, DIO1=26, RST=14, BUSY=27, VEXT=0</code>.</li></ul>' +
    '<b>Усилитель FEM (настраивается пинами без перепрошивки):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>Heltec V4.3 (KCT8103L):</b> <code>PWR=7, CSD=2, RX_EN=5, TX_EN=0</code> (<code>GPIO 5</code> автоматически ставит LOW на приём и HIGH на передачу).</li>' +
    '<li><b>Heltec V4.2 (GC1109):</b> <code>PWR=7, CSD=2, RX_EN=5, TX_EN=46</code>.</li>' +
    '<li><b>Heltec V3 / S3 Mini / C3 / ESP32 (без FEM):</b> <code>PWR=0, CSD=0, RX_EN=0, TX_EN=0</code>.</li></ul>',
  wifi: '<b>Максимум дальности Wi-Fi и защита LoRa от наводок:</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>8.5–11 дБм:</b> оптимально для квартиры — роутер ловит стабильно, а радио 2.4 ГГц не забивает приём LoRa на плате Heltec V4.</li>' +
    '<li><b>19.5 дБм + 802.11b:</b> максимум через бетонные стены (дача/гараж). Протокол 802.11b даёт +8..10 дБ к чувствительности.</li>' +
    '<li><b>Автоотключение AP:</b> при успешном подключении к роутеру станция сама гасит точку доступа <code>MeshNode-V4</code>, убирая импульсы маяка каждые 102 мс.</li>' +
    '<li><b>Режим 2 - ВЫКЛ:</b> полное обесточивание 2.4 ГГц для чистого радиоэфира LoRa (возврат в Wi-Fi — 6 кликов кнопки PRG).</li></ul>',
  btn: '<b>Управление кнопкой PRG (1–10 кликов + удержание):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>1 клик:</b> следующий слайд (или стоп звонка будильника/таймера).</li>' +
    '<li><b>2 клика:</b> поиск нод LoRa (или отметка «прочитано» на слайде Чата).</li>' +
    '<li><b>3 клика:</b> переключение 4 уровней яркости экрана.</li>' +
    '<li><b>4 клика:</b> вкл/выкл будильника.</li>' +
    '<li><b>5 кликов:</b> показать шпаргалку по кликам на экране часов.</li>' +
    '<li><b>6 кликов:</b> переключение канала 2.4 ГГц: <code>Wi-Fi -> BLE -> ВЫКЛ</code>.</li>' +
    '<li><b>7 кликов:</b> принудительное обновление погоды и GPS.</li>' +
    '<li><b>8 кликов:</b> инверсия цветов экрана.</li>' +
    '<li><b>9 кликов:</b> быстрый запуск/остановка таймера (5 мин).</li>' +
    '<li><b>10 кликов:</b> переключение карусели <code>Авто (А) <-> Ручной (Р)</code>.</li>' +
    '<li><b>Удержание (≥ 0.8 сек):</b> открыть экранное меню (1 клик — выбор, удержание — подтвердить).</li></ul>'
};
window.showHelp = function(t){var el=document.getElementById('help_body');el.style.whiteSpace='normal';el.innerHTML=window.helpDb[t]||'';document.getElementById('help_modal').style.display='flex';};

window.showHelp = function(t){var el=document.getElementById('help_body');el.style.whiteSpace='normal';el.innerHTML=window.helpDb[t]||'';document.getElementById('help_modal').style.display='flex';};
function searchPinout(e){const q=encodeURIComponent(document.getElementById('pin_q').value||'ESP32 pinout');const u=(e==='ya')?('https:/'+'/yandex'+'.ru/search/?text='):('https:/'+'/www.google'+'.com/search?q=');window.open(u+q,'_blank');}
function searchPinout(e){const q=encodeURIComponent(document.getElementById('pin_q').value||'ESP32 pinout');const u=(e==='ya')?('https:/'+'/yandex'+'.ru/search/?text='):('https:/'+'/www.google'+'.com/search?q=');window.open(u+q,'_blank');}
function toggleGear(){const g=document.getElementById('gear_box');g.style.display=(g.style.display==='none')?'block':'none';}
function syncMods(){
  let m=0;document.querySelectorAll('.mod-chk').forEach(c=>{if(c.checked)m|=parseInt(c.dataset.bit);});
  document.querySelectorAll('.tab[data-mod]').forEach(t=>{const b=parseInt(t.dataset.mod);t.style.display=(m===0||(m&b))?'inline-block':'none';});
  window.curModMask=m;
}
function applyPreset(v){
  if(!v)return;
  if(v==='zero'){document.querySelectorAll('input[type="number"]').forEach(i=>{if(!['gmtOffsetSec','koboldPort','bridgePort','mqttPort','loraBeaconSec','loraPosSec','loraHopLimit','loraTxPower','alarmHour','alarmMin','nightDimPct','ledNormPct','ledErrPct'].includes(i.id))i.value=0;});}
  else if(v==='v43'){
    const map={loraCsPin:8,loraDio1Pin:14,loraRstPin:12,loraBusyPin:13,loraSckPin:9,loraMisoPin:11,loraMosiPin:10,loraFemPwrPin:7,loraFemCsdPin:2,loraFemRxPin:5,loraVextPin:36,sensorSdaPin:17,sensorSclPin:18,extDispBus:2,extDispChip:2,extDispW:240,extDispH:320,extDispSdaMosi:45,extDispSclSclk:47,extDispCs:48,extDispDc:15,extDispRst:16,extDispBl:6,gpsPwrPin:34,gpsRxPin:42,gpsTxPin:41,batAdcPin:1,launcherBtnPin:33,ledLoraPin:100,ledMqttPin:101,ledWifiPin:102,ledBlePin:103,ledGpsPin:104,ledUsbPin:105,ledChgPin:106,ledBatPin:107,ledAlarmPin:108,ledTimerPin:109,ledAiPin:110,ledNetPin:111,rgbMode:1,rgbRPin:112,rgbGPin:113,rgbBPin:114};
    Object.keys(map).forEach(k=>{if(document.getElementById(k))document.getElementById(k).value=map[k];});
    document.getElementById('loraEnabled').checked=true;document.getElementById('pca9685Enabled').checked=true;
  } else if(v==='c3'){
    const map={loraCsPin:7,loraDio1Pin:3,loraRstPin:2,loraBusyPin:10,loraSckPin:4,loraMisoPin:5,loraMosiPin:6,loraFemRxPin:20,sensorSdaPin:8,sensorSclPin:9,batAdcPin:0,solarAdcPin:1,sdCsPin:21};
    Object.keys(map).forEach(k=>{if(document.getElementById(k))document.getElementById(k).value=map[k];});
    document.getElementById('loraEnabled').checked=true;
  }
}
function liveCrop(){fetch('/api/tft_crop?x='+tftCropX.value+'&y='+tftCropY.value+'&w='+tftCropW.value+'&h='+tftCropH.value+'&z='+tftZoomPct.value);}
function addNodeManual(){const id=document.getElementById('man_id').value.trim(),nm=document.getElementById('man_name').value.trim();if(id)fetch('/api/add_node?id='+encodeURIComponent(id)+'&name='+encodeURIComponent(nm)).then(()=>refreshState());}
function showTab(n){
  document.querySelectorAll('.tab').forEach((t,i)=>t.classList.toggle('active',i===n));
  document.querySelectorAll('.panel').forEach((p,i)=>p.classList.toggle('active',i===n));
  if(n===5)loadFsList();
}
function openSysLogs(){document.getElementById('sys_log_modal').style.display='flex';loadSysLogs();}
window.rawSysLogs='';
function loadSysLogs(){
  fetch('/api/syslogs').then(r=>r.text()).then(t=>{
    window.rawSysLogs=t;
    const esc=v=>String(v).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
    const el=document.getElementById('sys_log_view');
    el.innerHTML=t.split('\n').map(ln=>{
      if(!ln)return '';
      if(ln.startsWith('(DIAG:')||ln.startsWith('(CFG:'))
        return `<div style="margin-left:185px;padding-left:44px;text-indent:-44px;font-size:10px;color:#94a3b8;line-height:1.25;">${esc(ln)}</div>`;
      return `<div>${esc(ln)}</div>`;
    }).join('');
    el.scrollTop=el.scrollHeight;
  });
}
function openWifiModal(){document.getElementById('wifiModal').style.display='flex';loadSavedWifi();scanWifi();}
function loadSavedWifi(){fetch('/api/wifi_list').then(r=>r.json()).then(a=>{document.getElementById('wf_saved_box').innerHTML=a.map(s=>`<div style="display:flex;justify-content:space-between;padding:3px 0;border-bottom:1px solid #1e293b;"><span>${s}</span><button class="sec" style="margin:0;padding:2px 7px;font-size:11px;" onclick="delWifi('${s}')">Удалить</button></div>`).join('')||'Список пуст';});}
function delWifi(s){fetch('/api/wifi_del?s='+encodeURIComponent(s)).then(()=>loadSavedWifi());}
function scanWifi(){const b=document.getElementById('wf_scan_box');b.innerText='Сканирование...';fetch('/api/wifi_scan').then(r=>r.json()).then(a=>{b.innerHTML=a.map(x=>`<div style="display:flex;justify-content:space-between;align-items:center;padding:3px 0;border-bottom:1px solid #1e293b;"><span>${x.e?'🔒':'🔓'} <b>${x.s}</b> (${x.r} дБм)</span><button style="margin:0;padding:3px 8px;font-size:11px;" onclick="connWifi('${x.s}',${x.e})">Подключиться</button></div>`).join('')||'Сети не найдены';});}
function connWifi(s,enc){let p=enc?prompt('Введите пароль для '+s+':',''):'';if(enc&&p===null)return;document.getElementById('wifiSsid').value=s;document.getElementById('wifiPass').value=p;saveAll();}
function startWps(){fetch('/api/wifi_wps').then(r=>r.text()).then(t=>{document.getElementById('wps_box').innerText=t;let iv=setInterval(()=>{fetch('/api/wifi_wps_st').then(r=>r.json()).then(d=>{document.getElementById('wps_box').innerHTML=d.st+(d.p?` <b style="color:#4ade80">[Пароль: ${d.p}]</b>`:'');if(!d.act){clearInterval(iv);loadSavedWifi();}});},2500);});}
function copySysLogs(){const r=document.createRange();r.selectNodeContents(document.getElementById('sys_log_view'));const s=window.getSelection();s.removeAllRanges();s.addRange(r);const t=document.createElement('textarea');t.value=window.rawSysLogs||'';document.body.appendChild(t);t.select();document.execCommand('copy');document.body.removeChild(t);}
function downloadSysLogs(){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([window.rawSysLogs],{type:'text/plain'}));a.download='logs.txt';a.click();}
function loadCfg(){
  fetch('/api/config',{cache:'no-store'}).then(r=>r.json()).then(d=>{
    fields.forEach(k=>{const el=document.getElementById(k);if(el&&d[k]!==undefined){if(el.type==='checkbox')el.checked=!!d[k];else if(k==='gmtOffsetSec')el.value=String(Math.round((Number(d[k])/3600)*2)/2);else el.value=String(d[k]);}});
    const m=(d.alarmDaysMask!==undefined)?d.alarmDaysMask:127;
    for(let i=0;i<7;i++){const cb=document.getElementById('ad'+i);if(cb)cb.checked=!!(m&(1<<i));}
    if(d.car){
      Object.keys(d.car).forEach(k=>{const el=document.getElementById('car_'+k);if(el){if(el.type==='checkbox')el.checked=!!d.car[k];else el.value=String(d.car[k]);}});
      for(let i=1;i<=5;i++){if(d.car.scrChip)document.getElementById('car_scrChip_'+i).value=d.car.scrChip[i-1]||0;if(d.car.scrCs)document.getElementById('car_scrCs_'+i).value=d.car.scrCs[i-1]||0;if(d.car.scrRole)document.getElementById('car_scrRole_'+i).value=d.car.scrRole[i-1]||i;}
    }
    toggleEvMode(document.getElementById('car_powerType')?.value||'0');
    const mm=d.enabledModulesMask||0;window.curModMask=mm;
    document.querySelectorAll('.mod-chk').forEach(c=>{c.checked=!!(mm&parseInt(c.dataset.bit));});
    rebuildRelaysTable();syncMods();updBrightLabels();window.cfgLoaded=true;
  });
}
function updBrightLabels(){
  const bi=document.getElementById('internalOledBrightness'),be=document.getElementById('extDispBrightness'),ln=document.getElementById('ledNormPct'),le=document.getElementById('ledErrPct'),nt=document.getElementById('nightDimPct');
  if(bi){const t=`Яркость OLED (${bi.value} / ${Math.round(bi.value*100/255)}%)`;document.getElementById('lbl_br_int').innerText=t;bi.title=t;}
  if(be){const t=`Яркость внешнего экрана (${be.value} / ${Math.round(be.value*100/255)}%)`;document.getElementById('lbl_br_ext').innerText=t;be.title=t;}
  if(ln&&le){const t=`Яркость LED (Норма ${ln.value}% / Ошибка ${le.value}%)`;document.getElementById('lbl_br_led').innerText=t;ln.title='Норма: '+ln.value+'%';le.title='Ошибка: '+le.value+'%';}
  if(nt){const t=`Ночная яркость экранов и LED (${nt.value}%, с 23:00 до 06:00)`;document.getElementById('lbl_br_nt').innerText=t;nt.title=t;}
}
function saveAll(){
  if(!window.cfgLoaded){alert('Конфиг ещё не загружен с платы, сохранение заблокировано!');return;}
  const p=new URLSearchParams();
  fields.forEach(k=>{const el=document.getElementById(k);if(el){if(k==='gmtOffsetSec')p.append(k,String(Math.round((parseFloat(el.value)||0)*3600)));else p.append(k,el.type==='checkbox'?(el.checked?'1':'0'):el.value);}});
  let m=0;for(let i=0;i<7;i++){const cb=document.getElementById('ad'+i);if(cb&&cb.checked)m|=(1<<i);}
  p.append('alarmDaysMask',m);
  p.append('enabledModulesMask',window.curModMask||0);
  document.querySelectorAll('[id^="car_"]').forEach(el=>{if(el.id!=='car_cards_box')p.append(el.id,el.type==='checkbox'?(el.checked?'1':'0'):el.value);});
  for(let i=0;i<8;i++){
    const cp=document.getElementById('ch_p_'+i),cn=document.getElementById('ch_n_'+i),cm=document.getElementById('ch_m_'+i),ci=document.getElementById('ch_i_'+i);
    if(cp)p.append('rl_p'+i,cp.value);if(cn)p.append('rl_n'+i,cn.value);if(cm)p.append('rl_m'+i,cm.value);if(ci)p.append('rl_i'+i,ci.checked?'1':'0');
  }
  fetch('/api/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:p.toString()}).then(r=>{if(r.ok)alert('Сохранено! Перезагрузка...');else alert('Ошибка сохранения: '+r.status);});
}
function setBrightLive(){updBrightLabels();fetch('/api/brightness?int='+internalOledBrightness.value+'&ext='+extDispBrightness.value+'&ln='+ledNormPct.value+'&le='+ledErrPct.value+'&nd='+nightDimPct.value);}
function apiCmd(u){fetch(u).then(()=>refreshState());}
function getPhoneGeo(){navigator.geolocation.getCurrentPosition(p=>{document.getElementById('fixedLat').value=p.coords.latitude.toFixed(8);document.getElementById('fixedLon').value=p.coords.longitude.toFixed(8);document.getElementById('coordSource').value='2';});}
function sendChat(m){const i=document.getElementById('chat_in'),t=i.value.trim();if(!t)return;i.value='';fetch('/api/chat?mode='+m+'&to='+encodeURIComponent(document.getElementById('chat_to').value)+'&msg='+encodeURIComponent(t)).then(()=>refreshState());}
window.nodeSelLock={};
function toggleNode(id,c){window.nodeSelLock[id]={v:c,t:Date.now()+4000};fetch('/api/node_sel?id='+encodeURIComponent(id)+'&sel='+(c?'1':'0')).then(()=>refreshState());}
function copyKey(id){const el=document.getElementById(id),t=el.type;el.type='text';el.select();document.execCommand('copy');el.type=t;}
function togglePrivKey(){const el=document.getElementById('loraPrivKey');el.type=(el.type==='password')?'text':'password';}
function regenPkiKeys(){if(confirm('Сгенерировать новую пару ключей Curve25519? Старый публичный ключ перестанет работать.'))fetch('/api/gen_keys').then(r=>r.json()).then(d=>{document.getElementById('loraPrivKey').value=d.priv;document.getElementById('loraPubKey').value=d.pub;});}
function refreshState(){
  fetch('/api/state').then(r=>r.json()).then(s=>{
    document.getElementById('st_gps_t').innerText=s.gpsTime;document.getElementById('st_net_t').innerText=s.netTime;
    document.getElementById('st_lora_t').innerText=s.loraTime||'--:--:--';
    document.getElementById('st_esp_t').innerText=s.espTime||'--:--:--';
    document.getElementById('st_sys_t').innerText=new Date().toTimeString().slice(0,8);

    [1,2,3,4].forEach(i=>{const b=document.getElementById('sb_'+i);if(b)b.style.background=(s.tMan===i)?'#0284c7':((s.tAuto===i)?'#059669':'#334155');});
    document.getElementById('st_sats').innerText=s.sats;document.getElementById('st_acc').innerText=s.acc;
    document.getElementById('st_pwr').innerText=s.pwrStr||'';
    const taEl=document.getElementById('st_tmr_alm');
    if(s.taStr){taEl.style.display='block';taEl.innerText=s.taStr;}else{taEl.style.display='none';}
   document.getElementById('st_in').innerText=s.homeStr;document.getElementById('st_in_ext').innerText=s.homeExt||'';
    const wMeta=c=>(c===undefined||c<0)?['','']:(c===0?['☀️ ','Ясно']:(c===1?['🌤️ ','Преимущественно ясно']:(c===2?['⛅ ','Переменная облачность']:(c===3?['☁️ ','Пасмурно']:(c===45||c===48?['🌫️ ','Туман']:((c>=51&&c<=57)?['🌦️ ','Морось']:((c>=61&&c<=67)||(c>=80&&c<=82)?['🌧️ ','Дождь / Ливень']:((c>=71&&c<=77)||(c>=85&&c<=86)?['❄️ ','Снег / Снегопад']:((c>=95&&c<=99)?['⛈️ ','Гроза']:['🌡️ ','Погода ('+c+')'])))))))));
    const wm=wMeta(s.wCode),icoEl=document.getElementById('st_out_ico');
    icoEl.textContent=wm[0];icoEl.title=wm[1];
    const wEl=document.getElementById('st_out_wnd');
    if(s.wSpd!==null&&s.wSpd!==undefined&&s.wDir>=0){
      const toDeg=(s.wDir+180)%360,dirs=['С','СВ','В','ЮВ','Ю','ЮЗ','З','СЗ'],dTxt=dirs[Math.floor(((toDeg+22)%360)/45)];
      wEl.innerHTML='<span style="display:inline-block;transform:rotate('+toDeg+'deg);font-weight:700;">↑</span> '+dTxt+' '+Number(s.wSpd).toFixed(1)+' м/с';
    }else{wEl.textContent='';}
    document.getElementById('st_ldbg').innerText=s.ldbg;document.getElementById('st_out').innerText=s.netStr;
    document.getElementById('st_ip').innerText=s.ip;document.getElementById('st_mq').innerText=s.mqtt?'ONLINE':'OFF';
    const loraOk=(s.ldbg||'').indexOf('OK')>=0,aiOk=!!s.aiOn,lanOk=!!s.ip&&s.ip!=='0.0.0.0';
    document.getElementById('ind_lora').style.color=loraOk?'#4ade80':'#64748b';
    document.getElementById('ind_mq').style.color=s.mqtt?'#4ade80':'#64748b';
    document.getElementById('ind_ai').style.color=aiOk?'#4ade80':'#64748b';
    document.getElementById('ind_lan').style.color=lanOk?'#4ade80':'#64748b';
    const bAir=document.getElementById('btn_send_air'),bAi=document.getElementById('btn_send_ai');
    bAir.disabled=!(loraOk||s.mqtt);bAir.style.background=(loraOk||s.mqtt)?'#0284c7':'#334155';
    bAi.disabled=!aiOk;bAi.style.background=aiOk?'#059669':'#334155';
    document.getElementById('btn_r1').innerText='Реле 1: '+(s.r1?'ON':'OFF');document.getElementById('btn_r2').innerText='Реле 2: '+(s.r2?'ON':'OFF');
    document.getElementById('st_lcnt').innerText=s.lrx+'/'+s.ltx;
    const esc=v=>String(v).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
    const fmtSnr=v=>(v===undefined||v===null||v===0)?'-':Number(v).toFixed(1);
    const fmtAgo=sec=>(sec<60)?(sec+'с'):(sec<3600?Math.floor(sec/60)+'м':(sec<86400?Math.floor(sec/3600)+'ч':Math.floor(sec/86400)+'д'));
    window.lastState=s;
    const sortedNodes=(s.nodes||[]).slice().sort((a,b)=>(a.ago||0)-(b.ago||0));
    window.lastNodes=sortedNodes;
    document.getElementById('nodes_tbl').innerHTML=sortedNodes.map(n=>{const lk=window.nodeSelLock[n.id],isSel=(lk&&Date.now()<lk.t)?lk.v:!!n.sel,notes=[];if(isSel)notes.push('<span style="color:#4ade80">SAVED</span>');if(n.hid)notes.push('<span style="color:#f59e0b">СКРЫТАЯ</span>');return `<tr><td><input type="checkbox" ${isSel?'checked':''} onchange="toggleNode('${n.id}',this.checked)"></td><td><b>${esc(n.alias||n.lname)}</b>${n.pki?' 🔒':''}</td><td><b>${esc(n.name)}</b></td><td>${esc(n.id)}</td><td>${esc(n.via||'-')}</td><td>${esc(n.th)}</td><td>${n.rssi||'-'} / ${fmtSnr(n.snr)}</td><td>${fmtAgo(n.ago||0)}</td><td><button class="sec" style="margin:0;padding:2px 7px;" onclick="openNodeInfo('${n.id}')">Инфо</button></td><td style="font-size:11px;">${notes.join(' ')}</td></tr>`;}).join('');
    if(typeof drawLiveMapPreview==='function')drawLiveMapPreview(s);
    document.getElementById('home_nodes_tbl').innerHTML=sortedNodes.map(n=>`<tr><td>${esc(n.lname)}</td><td><b>${esc(n.name)}</b>${n.pki?' 🔒':''}</td><td>${esc(n.id)}</td><td>${esc(n.via)}</td><td>${n.rssi||'-'}</td><td>${fmtSnr(n.snr)}</td><td>${fmtAgo(n.ago||0)}</td></tr>`).join('');
    const cb=document.getElementById('chat_box'),atBot=(cb.scrollHeight-cb.scrollTop-cb.clientHeight)<28;
    cb.innerHTML=s.chat.map(m=>{
      const v=m.v||0,lCol=(v&1)?'#4ade80':'#475569',mCol=(v&2)?'#f59e0b':'#475569';
      const tag=v?`[<b style="color:${lCol}">L</b>|<b style="color:${mCol}">M</b>] `:'';
      return `<div class="msg"><b>[${esc(m.t)}]</b> ${tag}<b>${esc(m.s)}:</b> ${esc(m.txt)}</div>`;
    }).join('');
    if(atBot)cb.scrollTop=cb.scrollHeight;
    if(document.getElementById('nodeInfoModal').style.display==='flex'&&window.curInfoId)renderNodeInfoBody(window.curInfoId);
    const rxArr=(s.rxLog||[]).slice().reverse(), txArr=(s.txLog||[]).slice().reverse();
    document.getElementById('rx_log_box').innerHTML=rxArr.length?rxArr.map(x=>`<div>${esc(x)}</div>`).join(''):'<div style="color:#64748b;">Жду данных...</div>';
    document.getElementById('tx_log_box').innerHTML=txArr.length?txArr.map(x=>`<div>${esc(x)}</div>`).join(''):'<div style="color:#64748b;">Жду данных...</div>';
    const sel=document.getElementById('chat_to'),cv=sel.value;
    sel.innerHTML='<option value="broadcast">Общий канал</option>'+s.nodes.map(n=>`<option value="${n.id}">ЛС: ${n.name}</option>`).join('');
    if([...sel.options].some(o=>o.value===cv))sel.value=cv;
  });
}
function toggleRelayLora(id,c){fetch('/api/node_cfg?id='+encodeURIComponent(id)+'&rel='+(c?'1':'0'));}
function renderNodeInfoBody(id){
  const n=(window.lastNodes||[]).find(x=>x.id===id);if(!n)return;
  const batTxt=(n.bat>=0?n.bat+'%':'--')+(n.bv>0.1?` (${Number(n.bv).toFixed(2)}V)`:'');
  document.getElementById('ni_title').innerText=(n.alias||n.name)+' ('+n.id+')';
  document.getElementById('ni_body').innerHTML=`Имя в эфире: <b>${n.lname}</b> (${n.name})<br>Канал: <b>${n.via}</b> | RSSI: <b>${n.rssi}</b> | SNR: <b>${n.snr}</b><br>Телеметрия: <b>${n.th}</b> | АКБ: <b>${batTxt}</b><br>Координаты: <b>${n.lat||0}, ${n.lon||0}</b>`;
}
function openNodeInfo(id){
  const n=(window.lastNodes||[]).find(x=>x.id===id);if(!n)return;
  window.curInfoId=id;document.getElementById('ni_alias').value=n.alias||'';
  document.getElementById('ni_zone').value=n.zn||0;document.getElementById('ni_bridge').value=n.br||0;
  document.getElementById('ni_q_st').innerText='Запросы в эфир (want_response):';
  renderNodeInfoBody(id);document.getElementById('nodeInfoModal').style.display='flex';
}
function saveNodeAlias(){
  const u='/api/node_cfg?id='+encodeURIComponent(window.curInfoId)+'&alias='+encodeURIComponent(document.getElementById('ni_alias').value)+'&zn='+document.getElementById('ni_zone').value+'&br='+document.getElementById('ni_bridge').value;
  fetch(u).then(()=>refreshState());
}
function qNode(q){document.getElementById('ni_q_st').innerText='Запрос отправлен в эфир, ждём ответ...';fetch('/api/node_query?id='+encodeURIComponent(window.curInfoId)+'&q='+q);}
function setUiLang(v){fetch('/api/lang?v='+v).then(()=>location.reload());}
function syncTimeSrc(src){
  let u='/api/time_sync?src='+src;
  if(src===4)u+='&utc='+Math.floor(Date.now()/1000);
  fetch(u).then(()=>refreshState());
}
function openGeoMap(cap){
  document.getElementById('geoMapModal').style.display='flex';
  if(cap&&!window.mapCapMode)toggleMapCapture();
  if(window.L){renderGeoMap();return;}
  const box=document.getElementById('geo_map_box');
  box.innerHTML='<div style="padding:20px;color:#94a3b8;text-align:center;">Загрузка движка карты...</div>';
  const cdns=[
    '/api/fs_get?drv=sd&f=/maps/leaflet',
    '/api/fs_get?drv=lfs&f=/maps/leaflet',
    ['https:','','https://cloudflare.com','ajax','libs','leaflet','1.9.4','leaflet.min'].join('/'),
    ['https:','','cdn.jsdelivr.net','npm','leaflet@1.9.4','dist','leaflet'].join('/'),
    ['https:','','unpkg.com','leaflet@1.9.4','dist','leaflet'].join('/')
  ];
  let idx=0;
  function tryNext(){
    if(window.L){renderGeoMap();return;}
    if(idx>=cdns.length){box.innerHTML='<div style="padding:16px;color:#fbbf24;text-align:center;">Нет доступа к CDN карт (оффлайн). Используйте «Радар (Поиск маяка)» или подключите интернет.</div>';return;}
    const u=cdns[idx++];
    const c=document.createElement('link');c.rel='stylesheet';c.href=u+'.css';document.head.appendChild(c);
    const s=document.createElement('script');s.src=u+'.js';
    let done=false;const tm=setTimeout(()=>{if(!done){done=true;tryNext();}},3000);
    s.onload=()=>{if(!done){done=true;clearTimeout(tm);renderGeoMap();}};
    s.onerror=()=>{if(!done){done=true;clearTimeout(tm);tryNext();}};
    document.head.appendChild(s);
  }
  tryNext();
}
function renderGeoMap(){
  if(!window.L)return;const box=document.getElementById('geo_map_box');
  if(window.lMap)window.lMap.remove();
  const bLat=parseFloat(document.getElementById('fixedLat').value)||55.1711,bLon=parseFloat(document.getElementById('fixedLon').value)||59.6508;
  const p=document.getElementById('map_prov').value,ly=document.getElementById('map_layer').value;
  window.lMap=L.map(box,{crs:(p==='yandex'?L.CRS.EPSG3395:L.CRS.EPSG3857)}).setView([bLat,bLon],13);
  const h='https:'+'//';
  let url=h+'{s}.tile.openstreetmap.org/{z}/{x}/{y}.png';
  if(p==='google')url=h+['https://google.com','vt','lyrs='+ly+'&x={x}&y={y}&z={z}'].join('/');
  else if(p==='yandex')url=h+'core-renderer-tiles.maps.yandex.net/tiles?l='+(ly==='s'?'sat':'map')+'&x={x}&y={y}&z={z}&scale=1&lang=ru_RU';
  else if(p==='topo')url=h+'{s}.tile.opentopomap.org/{z}/{x}/{y}.png';
  L.tileLayer(url,{maxZoom:18}).addTo(window.lMap);
  const bTip=`<b>БАЗА (Я)</b><br>Коорд: ${bLat.toFixed(5)}, ${bLon.toFixed(5)}<br>Радиус покрытия: 3 км`;
  L.circle([bLat,bLon],{radius:3000,color:'#38bdf8',weight:1,fillOpacity:0.08}).addTo(window.lMap);
   const mkLbl=(txt,col)=>`<div style="display:flex;align-items:center;gap:4px;white-space:nowrap;transform:translate(-7px,-7px);"><span style="width:12px;height:12px;border-radius:50%;background:${col};border:2px solid #fff;box-shadow:0 0 4px #000;flex-shrink:0;"></span><span style="background:rgba(15,23,42,.85);color:#f8fafc;border:1px solid ${col};border-radius:4px;padding:1px 5px;font-size:11px;font-weight:700;">${txt}</span></div>`;
  L.marker([bLat,bLon],{icon:L.divIcon({className:'',html:mkLbl('Я (База)','#0284c7')})}).addTo(window.lMap).bindTooltip(bTip,{sticky:true}).bindPopup(bTip);
  (window.lastNodes||[]).filter(n=>Math.abs(n.lat)>0.1&&Math.abs(n.lon)>0.1).forEach(n=>{
    const dKm=(window.lMap.distance([bLat,bLon],[n.lat,n.lon])/1000).toFixed(2);
    const lbl=n.alias||n.name||n.id;
    const tip=`<b>${n.alias||n.lname||n.name}</b> (${n.id})<br>Канал: <b>${n.via}</b> | Дист: <b>${dKm} км</b><br>RSSI: <b>${n.rssi}</b> | SNR: <b>${n.snr}</b><br>Метео: <b>${n.th}</b> | АКБ: <b>${n.bat>=0?n.bat+'%':'--'}</b><br>Коорд: ${n.lat.toFixed(5)}, ${n.lon.toFixed(5)}`;
    const col=(n.via==='LoRa')?'#22c55e':'#f59e0b';
    L.circle([n.lat,n.lon],{radius:1500,color:col,weight:1,fillOpacity:0.06}).addTo(window.lMap);
    L.marker([n.lat,n.lon],{icon:L.divIcon({className:'',html:mkLbl(lbl,col)})}).addTo(window.lMap).bindTooltip(tip,{sticky:true}).bindPopup(tip);
    L.polyline([[bLat,bLon],[n.lat,n.lon]],{color:col,weight:1.5,dashArray:'4,4'}).addTo(window.lMap);
  });
}
window.fsCurDir='/';window.fsItems=[];
function fsJoin(d,n){return (d==='/'?'':d)+'/'+n;}
function fsCd(p){window.fsCurDir=p;document.getElementById('fs_path_lbl').innerText=p;loadFsList();}
function fsUp(){if(window.fsCurDir==='/')return;let p=window.fsCurDir.replace(/\/[^\/]+$/,'');fsCd(p||'/');}
function fsGetSel(){return [...document.querySelectorAll('.fs-cb:checked')].map(c=>c.dataset.name);}
function fsUpdateBtns(){const cnt=fsGetSel().length;document.querySelectorAll('.fs-act').forEach(b=>b.disabled=(cnt===0));}
function fsToggleAll(c){document.querySelectorAll('.fs-cb').forEach(x=>x.checked=c);fsUpdateBtns();}
function loadFsList(){
  const drv=document.getElementById('fs_drv').value;
  fetch('/api/fs_list?drv='+drv+'&dir='+encodeURIComponent(window.fsCurDir)).then(r=>r.json()).then(d=>{
    document.getElementById('fs_stats').innerText=`SRAM: ${(d.sram/1024).toFixed(1)} КБ | PSRAM: ${(d.psram/1024).toFixed(1)} КБ | LittleFS: ${(d.lfsUsed/1024).toFixed(1)}/${(d.lfsTot/1024).toFixed(0)} КБ | SD: ${d.sdOk?(d.sdUsed+'/'+d.sdTot+' КБ'):'нет'}`;
    const arr=(d.items||[]).sort((a,b)=>(b.d-a.d)||a.n.localeCompare(b.n));window.fsItems=arr;
    document.getElementById('fs_tbl').innerHTML=arr.map(f=>{
      const fp=fsJoin(window.fsCurDir,f.n);
      const nm=f.d?`<span style="cursor:pointer;color:#fbbf24;font-weight:700;" onclick="fsCd('${fp}')">📁 ${f.n}</span>`:`<span>📄 ${f.n}</span>`;
      const act=f.d?`<button class="sec" style="margin:0;padding:2px 7px;" onclick="fsCd('${fp}')">Открыть</button>`:`<button class="sec" style="margin:0;padding:2px 7px;" onclick="viewFs('${fp}')">Просмотр</button>`;
      return `<tr><td><input type="checkbox" class="fs-cb" data-name="${f.n}" onchange="fsUpdateBtns()"></td><td>${nm}</td><td>${f.d?'Папка':'Файл'}</td><td>${f.d?'-':f.s+' Б'}</td><td>${act}</td></tr>`;
    }).join('')||'<tr><td colspan="5">Папка пуста</td></tr>';
    fsUpdateBtns();
  });
}
function viewFs(fp){const drv=document.getElementById('fs_drv').value;fetch('/api/fs_get?drv='+drv+'&f='+encodeURIComponent(fp)).then(r=>r.text()).then(t=>{const v=document.getElementById('fs_view');v.style.display='block';v.innerText=t;});}
function fsMkdir(){const nm=prompt('Имя новой папки:');if(!nm)return;const drv=document.getElementById('fs_drv').value;fetch('/api/fs_op?op=mkdir&drv='+drv+'&p='+encodeURIComponent(fsJoin(window.fsCurDir,nm))).then(()=>loadFsList());}
function fsRenameSel(){const s=fsGetSel();if(!s.length)return;const nn=prompt('Новое имя для '+s[0]+':',s[0]);if(!nn||nn===s[0])return;const drv=document.getElementById('fs_drv').value;fetch('/api/fs_op?op=ren&drv='+drv+'&p='+encodeURIComponent(fsJoin(window.fsCurDir,s[0]))+'&dst='+encodeURIComponent(fsJoin(window.fsCurDir,nn))).then(()=>loadFsList());}
async function fsCopyMove(mv){
  const s=fsGetSel();if(!s.length)return;const sDrv=document.getElementById('fs_drv').value;
  const dDrv=prompt('Целевой диск (lfs = LittleFS, sd = microSD):',sDrv==='lfs'?'sd':'lfs');if(!dDrv)return;
  const dDir=prompt('Целевая папка (например /logs или /maps):',window.fsCurDir);if(!dDir)return;
  for(const n of s){await fetch(`/api/fs_op?op=${mv?'mv':'cp'}&drv=${sDrv}&ddrv=${dDrv}&p=${encodeURIComponent(fsJoin(window.fsCurDir,n))}&dst=${encodeURIComponent(fsJoin(dDir,n))}`);}
  loadFsList();
}
function fsPropsSel(){
  const s=fsGetSel();if(!s.length)return;const it=window.fsItems.find(x=>x.n===s[0]);if(!it)return;
  const fp=fsJoin(window.fsCurDir,it.n),dt=it.t>100000?new Date(it.t*1000).toLocaleString():'не задана';
  alert(`Свойства объекта:\nИмя: ${it.n}\nПуть: ${fp}\nДиск: ${document.getElementById('fs_drv').value.toUpperCase()}\nТип: ${it.d?'Папка':'Файл'}\nРазмер: ${it.s} Б (${(it.s/1024).toFixed(2)} КБ)\nИзменён: ${dt}`);
}
function fsDownloadSel(){const drv=document.getElementById('fs_drv').value;fsGetSel().forEach(n=>{const a=document.createElement('a');a.href='/api/fs_get?drv='+drv+'&f='+encodeURIComponent(fsJoin(window.fsCurDir,n));a.download=n;a.click();});}
async function fsDelSel(){const s=fsGetSel();if(!s.length||!confirm('Удалить выбранные ('+s.length+')?'))return;const drv=document.getElementById('fs_drv').value;for(const n of s){await fetch('/api/fs_op?op=del&drv='+drv+'&p='+encodeURIComponent(fsJoin(window.fsCurDir,n)));}loadFsList();}
async function uploadFsFile(){const inp=document.getElementById('fs_up_file');if(!inp.files.length)return;const drv=document.getElementById('fs_drv').value;for(const f of inp.files){const fd=new FormData();fd.append('file',f,f.name);await fetch('/api/fs_upload?drv='+drv+'&dir='+encodeURIComponent(window.fsCurDir),{method:'POST',body:fd});}inp.value='';loadFsList();}
function openRadarModal(){document.getElementById('radarModal').style.display='flex';renderRadar();}
function renderRadar(){
  const maxR=parseFloat(document.getElementById('rad_scale').value)||1000,flt=document.getElementById('rad_flt').value;
  const bLat=(parseFloat(document.getElementById('fixedLat').value)||55.1711)*Math.PI/180,bLon=(parseFloat(document.getElementById('fixedLon').value)||59.6508)*Math.PI/180;
  const pts=(window.lastNodes||[]).filter(n=>n.lat&&n.lon&&(flt==='all'||(n.via||'').indexOf(flt)>=0));
  let h='<svg viewBox="-165 -165 330 330" style="width:100%;height:100%"><circle r="50" fill="none" stroke="#1e293b"/><circle r="100" fill="none" stroke="#1e293b"/><circle r="150" fill="none" stroke="#1e293b"/><line x1="-155" y1="0" x2="155" y2="0" stroke="#1e293b"/><line x1="0" y1="-155" x2="0" y2="155" stroke="#1e293b"/><circle r="5" fill="#38bdf8"/><text x="8" y="4" fill="#38bdf8" font-size="10">Я</text>';
  pts.forEach(n=>{
    const lat=n.lat*Math.PI/180,lon=n.lon*Math.PI/180,dLat=lat-bLat,dLon=lon-bLon;
    const s1=Math.sin(dLat/2),s2=Math.sin(dLon/2),a=s1*s1+Math.cos(bLat)*Math.cos(lat)*s2*s2;
    const dist=6371000*2*Math.atan2(Math.sqrt(a),Math.sqrt(1-a));
    const az=(Math.atan2(Math.sin(dLon)*Math.cos(lat),Math.cos(bLat)*Math.sin(lat)-Math.sin(bLat)*Math.cos(lat)*Math.cos(dLon))*180/Math.PI+360)%360;
    const rr=Math.min(150,(dist/maxR)*150),rad=(az-90)*Math.PI/180,x=Math.cos(rad)*rr,y=Math.sin(rad)*rr;
    h+=`<g style="cursor:pointer" onclick="document.getElementById('rad_info').innerText='${n.alias||n.name}: ${Math.round(az)}°, ${Math.round(dist)}м, RSSI ${n.rssi}'"><circle cx="${x}" cy="${y}" r="5" fill="#4ade80"/><text x="${x+7}" y="${y+3}" fill="#f8fafc" font-size="10">${n.alias||n.name}</text></g>`;
  });
  document.getElementById('radar_box').innerHTML=h+'</svg>';
}
const magDb={
  Europe:{Kaliningrad:6.2,Moscow:11.6,Samara:12.8,London:0.6,Berlin:4.3,Istanbul:6.1},
  Asia:{Yekaterinburg:12.5,Omsk:10.4,Novosibirsk:8.1,Krasnoyarsk:4.2,Irkutsk:-2.8,Yakutsk:-15.8,Vladivostok:-9.4,Kamchatka:-5.5,Tokyo:-7.8,Beijing:-7.2},
  America:{New_York:-12.6,Chicago:-4.1,Denver:7.8,Los_Angeles:11.4,Anchorage:14.2,Sao_Paulo:-21.5},
  Pacific:{Perth:-1.5,Sydney:12.7,Auckland:19.8}
};
function openMagModal(){
  const cSel=document.getElementById('mag_cont');
  cSel.innerHTML=Object.keys(magDb).map(k=>`<option value="${k}">${k}</option>`).join('');
  fillMagCities();
  const lat=parseFloat(document.getElementById('fixedLat').value)||55.0,lon=parseFloat(document.getElementById('fixedLon').value)||60.0;
  document.getElementById('noaa_lnk').href=['https:','','www.ngdc.noaa.gov','geomag','calculators','magcalc.shtml'].join('/')+'#declination';
  document.getElementById('magModal').style.display='flex';
}
function fillMagCities(){
  const c=document.getElementById('mag_cont').value,mSel=document.getElementById('mag_city');
  mSel.innerHTML=Object.entries(magDb[c]||{}).map(([k,v])=>`<option value="${v}">${k} (${v>=0?'+':''}${v}°)</option>`).join('');
  pickMagCity();
}
function pickMagCity(){document.getElementById('magDeclination').value=document.getElementById('mag_city').value;}
function autoCalcMag(){
  const apply=(lat,lon)=>{
    const rLat=lat*0.0174533,rLon=lon*0.0174533;
    const dec=(11.5*Math.sin(rLon-0.52)*Math.cos(rLat*0.8)-4.2*Math.sin(2*rLon-1.1)).toFixed(1);
    document.getElementById('magDeclination').value=dec;
  };
  const lat=parseFloat(document.getElementById('fixedLat').value),lon=parseFloat(document.getElementById('fixedLon').value);
  if(Math.abs(lat)>0.1||Math.abs(lon)>0.1)apply(lat,lon);
  else if(navigator.geolocation)navigator.geolocation.getCurrentPosition(p=>{fixedLat.value=p.coords.latitude.toFixed(5);fixedLon.value=p.coords.longitude.toFixed(5);apply(p.coords.latitude,p.coords.longitude);});
}
function initBusAndRelays(){
  const bBox=document.getElementById('bus_lines_box');if(!bBox)return;
  bBox.innerHTML=[1,2,3].map(n=>`<div style="padding:6px 0;${n>1?'border-top:1px solid #334155;':''}">
    <div style="font-size:12px;color:#38bdf8;margin-bottom:4px;"><b>Линия шины ${n}</b></div>
    <div style="display:grid;grid-template-columns:1.1fr 1fr 1fr;gap:4px;">
      <select id="bus_if_${n}"><option value="0">Отсутствует</option><option value="1">I2C-0 (SDA/SCL)</option><option value="2">I2C-1 (SDA/SCL)</option><option value="3">SPI-1 (FSPI)</option><option value="4">SPI-2 (HSPI)</option></select>
      <select id="bus_slA_${n}" onchange="rebuildRelaysTable()"><option value="0">Порты: Отсутствует</option><option value="8">PCF8574 (8 пин)</option><option value="16">MCP23017 (16 пин)</option><option value="24">MCP + PCF (24 пин)</option><option value="32">2× MCP23017 (32 пин)</option></select>
      <select id="bus_slB_${n}" onchange="rebuildRelaysTable()"><option value="0">ШИМ: Отсутствует</option><option value="16">PCA9685 (16 пин)</option><option value="24">24 пин ШИМ</option><option value="32">2× PCA9685 (32 пин)</option></select>
    </div></div>`).join('');
  rebuildRelaysTable();
}
function rebuildRelaysTable(){
  const box=document.getElementById('relays_cfg_box');if(!box)return;
  const espPins=[
    [4,'GPIO 4 (Свободный I/O)'],[19,'GPIO 19 (Свободный I/O)'],[20,'GPIO 20 (Свободный I/O)'],[21,'GPIO 21 (I/O / VEXT V3)'],
    [33,'GPIO 33 (Кнопка / I/O)'],[35,'GPIO 35 (Встр. LED V4/V3)'],[37,'GPIO 37 (ADC / I/O)'],[38,'GPIO 38 (I2S BCLK / I/O)'],
    [39,'GPIO 39 (I2S LRC / I/O)'],[40,'GPIO 40 (I2S DIN / I/O)'],[43,'GPIO 43 (UART0 TX / I/O)'],[44,'GPIO 44 (UART0 RX / I/O)'],
    [45,'GPIO 45 (SPI1 MOSI / I/O)'],[46,'GPIO 46 (Вход / FEM TX)'],[47,'GPIO 47 (SPI1 SCLK / I/O)'],[48,'GPIO 48 (SPI1 CS / RGB)']
  ];
  let rows=espPins.map(([p,dsc])=>({p,dsc}));
  [1,2,3].forEach(n=>{
    const a=parseInt(document.getElementById('bus_slA_'+n)?.value||0),b=parseInt(document.getElementById('bus_slB_'+n)?.value||0);
    for(let k=0;k<a;k++)rows.push({p:200+k,dsc:`Линия ${n}: Порт MCP/PCF #${k}`});
    for(let k=0;k<b;k++)rows.push({p:100+k,dsc:`Линия ${n}: ШИМ PCA9685 #${k}`});
  });
  const busyMap={};
  const addBusy=(id,lbl,hint)=>{const v=parseInt(document.getElementById(id)?.value||0);if(v>0&&v<255)busyMap[v]={lbl,hint};};
  addBusy('sensorSdaPin','I2C SDA (Датчики)','Занят I2C SDA: реле вешать нельзя. Можно параллельно повесить I2C-датчики (BME280, AHT20, SHT31 уличный до 1.5 м, BH1750) или расширители MCP23017/PCA9685.');
  addBusy('sensorSclPin','I2C SCL (Датчики)','Занят I2C SCL: реле вешать нельзя. Можно параллельно повесить I2C-датчики (BME280, AHT20, SHT31 уличный до 1.5 м, BH1750) или расширители MCP23017/PCA9685.');
  addBusy('sensorDs18Pin','1-Wire DS18B20','Занят шиной 1-Wire: реле вешать нельзя. Можно повесить параллельно несколько датчиков DS18B20.');
  addBusy('gpsRxPin','UART GPS RX','Занят приёмником GPS: реле и датчики вешать нельзя.');
  addBusy('gpsTxPin','UART GPS TX','Занят передатчиком GPS: реле и датчики вешать нельзя.');
  addBusy('gpsPwrPin','Питание GPS PWR','Занят управлением питания GPS.');
  addBusy('extDispSdaMosi','SPI/I2C Экран MOSI','Занят шиной дисплея: реле вешать нельзя. При SPI можно повесить другой SPI-экран с отдельным CS.');
  addBusy('extDispSclSclk','SPI/I2C Экран SCLK','Занят тактированием дисплея: реле вешать нельзя.');
  addBusy('i2sBclkPin','Звук I2S BCLK','Занят аудиоусилителем MAX98357A: реле вешать нельзя.');
  addBusy('i2sLrcPin','Звук I2S LRC','Занят аудиоусилителем MAX98357A: реле вешать нельзя.');
  addBusy('i2sDinPin','Звук I2S DIN','Занят аудиоусилителем MAX98357A: реле вешать нельзя.');
  addBusy('buzzerPin','Пищалка (Бузер)','Занят звуковым излучателем будильника.');
  addBusy('launcherBtnPin','Кнопка Лаунчера','Занят кнопкой быстрого меню/лаунчера.');
  Object.keys(busyMap).forEach(pk=>{const pNum=parseInt(pk);if(!rows.some(r=>r.p===pNum))rows.unshift({p:pNum,dsc:busyMap[pNum].lbl});});
  let h='<table><thead><tr><th style="width:62px;">Пин</th><th>Подпись (до 32 симв.)</th><th style="width:165px;">Режим</th><th style="width:36px;">Инв</th></tr></thead><tbody>';
  rows.forEach((r,i)=>{
    const b=busyMap[r.p],rowBg=b?'background:rgba(100,116,139,0.22);color:#94a3b8;':'',tip=b?(b.lbl+' — '+b.hint):r.dsc;
    h+=`<tr style="${rowBg}" title="${tip}"><td><input type="number" id="ch_p_${i}" value="${r.p}" title="${tip}" style="padding:3px;${b?'color:#94a3b8;':''}"></td><td><input type="text" maxlength="32" id="ch_n_${i}" placeholder="${b?b.lbl:r.dsc}" title="${tip}" style="padding:3px;${b?'color:#94a3b8;':''}"></td><td><select id="ch_m_${i}" title="${tip}" style="padding:3px;${b?'color:#94a3b8;':''}">${b?'<option value="99" selected>Системный (занят)</option>':''}<option value="0">Выкл</option><option value="1">Сист. индикатор</option><option value="2">Реле: Фиксация</option><option value="3">Реле: Импульс 0.5с</option><option value="4">Реле: Импульс 1с</option><option value="5">Реле: Таймер/Буд.</option><option value="6">ШИМ: Яркость/Обороты</option><option value="7">Серво 180°</option><option value="8">Серво 270°</option><option value="9">Серво 360°</option><option value="10">Мотор H-Bridge</option><option value="11">Шаговый STEP/DIR</option></select></td><td style="text-align:center;"><input type="checkbox" id="ch_i_${i}" title="Инверсия активного уровня (LOW вместо HIGH)"></td></tr>`;
  });
  box.innerHTML=h+'</tbody></table>';
}

window.mapCapMode=false;window.mapTileCache={u:'',img:null};
function drawLiveMapPreview(s){
  const cv=document.getElementById('map_prev_cv');if(!cv)return;
  const ctx=cv.getContext('2d'),w=cv.width,h=cv.height;
  const lat=(s&&Math.abs(s.lat)>0.1)?s.lat:(parseFloat(document.getElementById('fixedLat').value)||55.1711);
  const lon=(s&&Math.abs(s.lon)>0.1)?s.lon:(parseFloat(document.getElementById('fixedLon').value)||59.6508);
  const scM=(s&&s.mapSc>50)?s.mapSc:1000;
  const z=Math.max(10,Math.min(16,Math.round(Math.log2(156543.03*Math.cos(lat*Math.PI/180)*48/scM))));
  const n=Math.pow(2,z),xt=Math.floor((lon+180)/360*n),yt=Math.floor((1-Math.log(Math.tan(lat*Math.PI/180)+1/Math.cos(lat*Math.PI/180))/Math.PI)/2*n);
  const u=['https:','','tile.openstreetmap.org',z,xt,yt+'.png'].join('/');
  const paint=(im)=>{
    ctx.save();ctx.fillStyle='#0b192c';ctx.fillRect(0,0,w,h);
    const hd=(s&&s.hdg>=0)?(-s.hdg*Math.PI/180):0;
    ctx.translate(w/2,h/2);ctx.rotate(hd);
    if(im)ctx.drawImage(im,-w/2,-h/2,w,h);
    (window.lastNodes||[]).filter(nd=>Math.abs(nd.lat)>0.1&&Math.abs(nd.lon)>0.1).forEach(nd=>{
      const dy=(nd.lat-lat)*111320,dx=(nd.lon-lon)*111320*Math.cos(lat*Math.PI/180);
      const px=(dx/scM)*24,py=-(dy/scM)*20;
      if(Math.abs(px)<w/2&&Math.abs(py)<h/2){ctx.fillStyle=(nd.via==='LoRa')?'#22c55e':'#f59e0b';ctx.beginPath();ctx.arc(px,py,2.5,0,6.28);ctx.fill();}
    });
    ctx.restore();ctx.strokeStyle='#ef4444';ctx.beginPath();ctx.moveTo(w/2-4,h/2);ctx.lineTo(w/2+4,h/2);ctx.moveTo(w/2,h/2-4);ctx.lineTo(w/2,h/2+4);ctx.stroke();
  };
  if(window.mapTileCache.u===u&&window.mapTileCache.img){paint(window.mapTileCache.img);return;}
  const im=new Image();im.crossOrigin='anonymous';
  im.onload=()=>{window.mapTileCache={u,img:im};paint(im);sendMapTileToEsp(im,s);};im.onerror=()=>paint(null);im.src=u;
}
function sendMapTileToEsp(im,s){
  const lat=(s&&Math.abs(s.lat)>0.1)?s.lat:(parseFloat(document.getElementById('fixedLat').value)||55.1711);
  const lon=(s&&Math.abs(s.lon)>0.1)?s.lon:(parseFloat(document.getElementById('fixedLon').value)||59.6508);
  const scM=(s&&s.mapSc>50)?s.mapSc:(parseInt(document.getElementById('radarScaleM').value)||1000);
  const dLat=scM/111320,dLon=scM/(111320*Math.cos(lat*Math.PI/180));
  const q=`[out:json][timeout:8];(way["highway"](${lat-dLat},${lon-dLon},${lat+dLat},${lon+dLon});way["waterway"](${lat-dLat},${lon-dLon},${lat+dLat},${lon+dLon}););out geom;`;
  fetch('https://overpass-api.de',{method:'POST',body:q}).then(r=>r.json()).then(d=>{
    const c=document.createElement('canvas');c.width=64;c.height=46;
    const g=c.getContext('2d');g.fillStyle='#09180d';g.fillRect(0,0,64,46);
    const hd=(s&&s.hdg>=0)?(-s.hdg*Math.PI/180):0,cosH=Math.cos(hd),sinH=Math.sin(hd);
    (d.elements||[]).forEach(el=>{
      if(!el.geometry)return;
      const isW=!!(el.tags&&el.tags.waterway);
      g.strokeStyle=isW?'#38bdf8':'#facc15';g.lineWidth=isW?2:1.2;g.beginPath();
      el.geometry.forEach((pt,idx)=>{
        const dy=(pt.lat-lat)*111320,dx=(pt.lon-lon)*111320*Math.cos(lat*Math.PI/180);
        const rx=dx*cosH-dy*sinH,ry=dx*sinH+dy*cosH;
        const px=32+(rx/scM)*30,py=23-(ry/scM)*21;
        if(idx===0)g.moveTo(px,py);else g.lineTo(px,py);
      });
      g.stroke();
    });
    const px=g.getImageData(0,0,64,46).data,out=new Uint8Array(368+2944);
    for(let i=0;i<64*46;i++){
      const r=px[i*4],gr=px[i*4+1],b=px[i*4+2];
      if(r>60||b>100)out[i>>3]|=(1<<(i&7));
      out[368+i]=(r&0xE0)|((gr>>3)&0x1C)|(b>>6);
    }
    let hex='';for(let i=0;i<out.length;i++)hex+=out[i].toString(16).padStart(2,'0');
    fetch('/api/map_tile',{method:'POST',headers:{'Content-Type':'text/plain'},body:hex});
  }).catch(()=>{});
}
function toggleMapCapture(){
  const ret=document.getElementById('map_reticle'),btn=document.getElementById('btn_cap_map');
  if(!window.mapCapMode){window.mapCapMode=true;ret.style.display='flex';btn.innerText='Зафиксировать в превью';btn.className='warn';}
  else{
    window.mapCapMode=false;ret.style.display='none';btn.innerText='Захват области для экрана';btn.className='ok';
    if(window.lMap){
      const c=window.lMap.getCenter(),z=window.lMap.getZoom();
      const scM=Math.round(156543.03*Math.cos(c.lat*Math.PI/180)/Math.pow(2,z)*64);
      document.getElementById('fixedLat').value=c.lat.toFixed(8);document.getElementById('fixedLon').value=c.lng.toFixed(8);
      window.mapTileCache.u='';
      fetch('/api/map_snap?lat='+c.lat.toFixed(8)+'&lon='+c.lng.toFixed(8)+'&sc='+scM).then(()=>refreshState());
    }
  }
}

function initCarUi(){
  const box=document.getElementById('car_cards_box');if(!box)return;
  const q='<span class="qbtn" onclick="showHelp(\'bus\')">?</span>';
  box.innerHTML=`
  <div class="card"><h4>1. Двигатель, CAN / OBD-II и Топливо ${q}</h4>
    <label>Шина CAN / OBD-II (Режим / TX-CS / RX-INT / кбит)</label>
    <div style="display:grid;grid-template-columns:1.3fr 1fr 1fr 1fr;gap:4px;"><select id="car_canMode"><option value="0">Выкл</option><option value="1">TWAI (S3)</option><option value="2">MCP2515</option></select><input type="number" id="car_canPin1" placeholder="TX/CS"><input type="number" id="car_canPin2" placeholder="RX/INT"><input type="number" id="car_canSpeed" placeholder="500"></div>
    <label>Температура: Двигатель (ОЖ) / Салон (пины)</label>
    <div style="display:flex;gap:4px;"><input type="number" id="car_tempEngPin" placeholder="ДВС"><input type="number" id="car_tempCabPin" placeholder="Салон"></div>
    <label>Обороты (Холл) / Цилиндры / Скорость (ДСА) / Имп.100м</label>
    <div style="display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:4px;"><input type="number" id="car_rpmPin" placeholder="RPM"><select id="car_cylCount"><option value="1">1 цил</option><option value="2">2 цил</option><option value="3">3 цил</option><option value="4" selected>4 цил</option><option value="5">5 цил</option><option value="6">6 цил</option><option value="8">8 цил</option></select><input type="number" id="car_speedPin" placeholder="ДСА"><input type="number" id="car_speedPpm" placeholder="600"></div>
    <div id="ice_fuel_blk">
      <label>Бензобак (ДУТ пин / Расчёт / Объём л / Баз. л/100км)</label>
      <div style="display:grid;grid-template-columns:1fr 1.3fr 1fr 1fr;gap:4px;"><input type="number" id="car_fuelPin" placeholder="ДУТ"><select id="car_fuelMode"><option value="0">Формула</option><option value="1">По ДУТ</option></select><input type="number" id="car_fuelTankL" placeholder="50л"><input type="number" step="0.1" id="car_fuelBaseL100" placeholder="8.5"></div>
      <label>Калибровка резистора бака (Ом): Пустой / 50% / Полный</label>
      <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;"><input type="number" id="car_fuelR0" placeholder="10 Ом"><input type="number" id="car_fuelR50" placeholder="150 Ом"><input type="number" id="car_fuelR100" placeholder="330 Ом"></div>
      <label title="При открытом лючке и включении зажигания — писк и крупное предупреждение на экране!">Лючок бензобака: Мотор открытия / Концевик лючка</label>
      <div style="display:flex;gap:4px;"><input type="number" id="car_fuelFlapMotPin" placeholder="Мотор"><input type="number" id="car_fuelFlapSwPin" placeholder="Концевик"></div>
    </div>
    <div id="ev_brain_blk" style="display:none;border-top:1px solid #334155;margin-top:6px;padding-top:6px;">
      <b style="color:#4ade80;font-size:12px;">⚡ Управление электромобилем (EV-Мозг)</b>
      <label>Газ (Датчик 1 / 2) / ШИМ Инвертор / Тормоз / PRND</label>
      <div style="display:grid;grid-template-columns:repeat(5,1fr);gap:4px;"><input type="number" id="car_evGas1Pin" placeholder="Г1"><input type="number" id="car_evGas2Pin" placeholder="Г2"><input type="number" id="car_evPwmPin" placeholder="ШИМ"><input type="number" id="car_evBrakePin" placeholder="Торм"><input type="number" id="car_evPrndPin" placeholder="PRND"></div>
      <label>Контактор Предзаряд / Главный / DC-DC 12В / Помпа / Заряд</label>
      <div style="display:grid;grid-template-columns:repeat(5,1fr);gap:4px;"><input type="number" id="car_evContPrePin" placeholder="Pre"><input type="number" id="car_evContMainPin" placeholder="Main"><input type="number" id="car_evDcdcPin" placeholder="DCDC"><input type="number" id="car_evPumpPin" placeholder="Помпа"><input type="number" id="car_evChgLockPin" placeholder="Порт"></div>
    </div>
  </div>
  <div class="card"><h4>2. Контроль напряжений и Питание ${q}</h4>
    <label>ACC / Зажигание (IGN) / Авто-АКБ / +D Генератора</label>
    <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;"><input type="number" id="car_pAccPin" placeholder="ACC"><input type="number" id="car_pIgnPin" placeholder="IGN"><input type="number" id="car_pBatPin" placeholder="АКБ"><input type="number" id="car_pGenPin" placeholder="+D Ген"></div>
    <label>Бортсеть ПК / Внешн. питание USB-хаба 5В / Делитель / Порог +D</label>
    <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;"><input type="number" id="car_pPcPin" placeholder="ПК"><input type="number" id="car_pHub5vPin" placeholder="Хаб 5В"><input type="number" step="0.01" id="car_pDivMult" placeholder="5.70"><input type="number" step="0.1" id="car_pGenThr" placeholder="13.3В"></div>
    <h4 style="margin-top:10px;">3. Охрана, Иммобилайзер и Пульт ${q}</h4>
    <label>Блокировка стартера / Сирена / ДХО (пины)</label>
    <div style="display:grid;grid-template-columns:repeat(3,1fr);gap:4px;"><input type="number" id="car_starterLockPin" placeholder="Стартер"><input type="number" id="car_sirenPin" placeholder="Сирена"><input type="number" id="car_drlPin" placeholder="ДХО"></div>
    <label>RFID / NFC (CS / IRQ) и разрешённые UID меток</label>
    <div style="display:grid;grid-template-columns:65px 65px 1fr;gap:4px;"><input type="number" id="car_rfidCsPin" placeholder="CS"><input type="number" id="car_rfidIrqPin" placeholder="IRQ"><input type="text" id="car_rfidUids" placeholder="UID1, UID2..."></div>
    <label>Радиоканал пульта / Пин / MAC / Пароль</label>
    <div style="display:grid;grid-template-columns:1.2fr 60px 1fr 1fr;gap:4px;"><select id="car_remoteMode"><option value="0">Wi-Fi/BLE</option><option value="1">433 МГц</option><option value="2">LoRa PKI</option></select><input type="number" id="car_remotePin" placeholder="Пин"><input type="text" id="car_remoteMac" placeholder="MAC"><input type="password" id="car_remotePass" placeholder="Пароль"></div>
    <label class="chk"><input type="checkbox" id="car_remoteParanoid"> Режим параноика (только с доверенной ноды LoRa)</label>
  </div>
  <div class="card"><h4>4. Двери, ЦЗ (2/5-пров.), Салон и Жидкости ${q}</h4>
    <label>Концевики дверей (Режим / Вод / Пасс / ЗадЛ / ЗадП)</label>
    <div style="display:grid;grid-template-columns:1.2fr repeat(4,1fr);gap:4px;"><select id="car_doorSwMode"><option value="0">Общий</option><option value="1">Раздел.</option></select><input type="number" id="car_doorFlPin" placeholder="Вод"><input type="number" id="car_doorFrPin" placeholder="Пасс"><input type="number" id="car_doorRlPin" placeholder="ЗЛ"><input type="number" id="car_doorRrPin" placeholder="ЗП"></div>
    <label>Капот / Багажник (концевики) и Моторы (Багажник / Капот)</label>
    <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;"><input type="number" id="car_hoodSwPin" placeholder="К.Кап"><input type="number" id="car_trunkSwPin" placeholder="К.Баг"><input type="number" id="car_trunkMotPin" placeholder="М.Баг"><input type="number" id="car_hoodMotPin" placeholder="М.Кап"></div>
    <label>Центральный замок (Тип машинок / Откр / Закр / Статус / 5-пров)</label>
    <div style="display:grid;grid-template-columns:1.4fr repeat(4,1fr);gap:4px;"><select id="car_czType"><option value="0">2-пров.</option><option value="1">5-пр Вод</option><option value="2">5-пр Пер</option><option value="3">Штат.ЦЗ</option></select><input type="number" id="car_czOpenPin" placeholder="Откр"><input type="number" id="car_czClosePin" placeholder="Закр"><input type="number" id="car_czStatPin" placeholder="Стат"><input type="number" id="car_cz5wPin" placeholder="5пр"></div>
    <label>Сиденья (Вод / Пасс) и Ремни безопасности (Вод / Пасс)</label>
    <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;"><input type="number" id="car_seatDrvPin" placeholder="Сид.В"><input type="number" id="car_seatPasPin" placeholder="Сид.П"><input type="number" id="car_beltDrvPin" placeholder="Рем.В"><input type="number" id="car_beltPasPin" placeholder="Рем.П"></div>
    <label>Датчики жидкостей: Масло / Охлаждайка / Омывайка</label>
    <div style="display:grid;grid-template-columns:repeat(3,1fr);gap:4px;"><input type="number" id="car_liqOilPin" placeholder="Масло"><input type="number" id="car_liqCoolPin" placeholder="ОЖ"><input type="number" id="car_liqWashPin" placeholder="Омыв."></div>
  </div>
  <div class="card"><h4>5. Парковка, Камеры (MJPEG) и Приборка ${q}</h4>
    <label>Задний ход (Фонарь ЗХ) / Сонар (Trig / Echo) / Пищалки (Салон / ЗХ)</label>
    <div style="display:grid;grid-template-columns:repeat(5,1fr);gap:4px;"><input type="number" id="car_revSwPin" placeholder="ЗХ"><input type="number" id="car_sonarTrigPin" placeholder="Trig"><input type="number" id="car_sonarEchoPin" placeholder="Echo"><input type="number" id="car_buzCabPin" placeholder="Салон"><input type="number" id="car_buzRevPin" placeholder="Улица"></div>
    <label>Камера 1 (Регистратор на флешку) / Пин / Камера 2 (ЗХ) / Пин / FPS</label>
    <div style="display:grid;grid-template-columns:1.2fr 55px 1.2fr 55px 55px;gap:4px;"><select id="car_cam1Mode"><option value="0">Выкл</option><option value="1">USB-Хаб</option><option value="2">DVP</option><option value="3">Wi-Fi</option></select><input type="number" id="car_cam1Pin" placeholder="Пин"><select id="car_cam2Mode"><option value="0">Выкл</option><option value="1">USB-Хаб</option><option value="2">DVP</option><option value="3">Wi-Fi</option></select><input type="number" id="car_cam2Pin" placeholder="Пин"><input type="number" id="car_cam2Fps" min="1" max="30" placeholder="30"></div>
    <label>Роль экрана и Скин цифровой приборной панели</label>
    <div style="display:flex;gap:4px;"><select id="car_dashRole"><option value="0">Доп. БК (2.4")</option><option value="1">Взамен штатной приборки</option></select><select id="car_dashSkin"><option value="0">Классика (2 шкалы)</option><option value="1">Спорт / Киберпанк</option><option value="2">Night Panel</option><option value="3">Электромобиль EV</option></select></div>
    <label>Источник данных: Скорость / Обороты / Топливо</label>
    <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;"><select id="car_srcSpeed"><option value="0">Скор: ДСА</option><option value="1">Скор: CAN</option><option value="2">Скор: GPS</option></select><select id="car_srcRpm"><option value="0">RPM: Холл</option><option value="1">RPM: CAN</option></select><select id="car_srcFuel"><option value="0">Бак: ДУТ</option><option value="1">Бак: CAN</option></select></div>
  </div>`;
}
function finishCarUi(){
  const box=document.getElementById('car_cards_box');if(!box)return;
  const q='<span class="qbtn" onclick="showHelp(\'bus\')">?</span>';
  let scrRows=[1,2,3,4,5].map(i=>`<div style="display:grid;grid-template-columns:36px 1fr 52px 1.3fr;gap:3px;margin-top:3px;align-items:center;"><span style="font-size:11px;color:#94a3b8;">Эк.${i}</span><select id="car_scrChip_${i}" title="Тип и размер дисплея"><option value="0">Выкл</option><option value="1">TFT 2.4"</option><option value="2">TFT 3.5"</option><option value="3">TFT 4.0"</option><option value="4">OLED</option></select><input type="number" id="car_scrCs_${i}" placeholder="CS" title="Пин выбора экрана CS"><select id="car_scrRole_${i}" title="Виджет (30 FPS спидометр/тахометр/ЗХ, 15 FPS остальные)"><option value="1">1:Спидом+Лампы</option><option value="2">2:Тахом/EV-Тяга</option><option value="3">3:Карта GPS+Путь</option><option value="4">4:Суточник+Расх</option><option value="5">5:Бак+Жижа+Вольт</option><option value="6">6:Камера ЗХ</option></select></div>`).join('');
  const c4=box.children[3];
  if(c4)c4.innerHTML=`<h4>4. Парковка, Камеры и Приборка (2-1-2 / 1-3-1) ${q}</h4>
    <label>Задний ход / Сонар (Trig / Echo) / Пищалки (Салон / Улица)</label>
    <div style="display:grid;grid-template-columns:repeat(5,1fr);gap:4px;"><input type="number" id="car_revSwPin" placeholder="ЗХ"><input type="number" id="car_sonarTrigPin" placeholder="Trig"><input type="number" id="car_sonarEchoPin" placeholder="Echo"><input type="number" id="car_buzCabPin" placeholder="Салон"><input type="number" id="car_buzRevPin" placeholder="Улица"></div>
    <label>Камера 1 (Регистр.) / Пин / Камера 2 (ЗХ) / Пин / FPS</label>
    <div style="display:grid;grid-template-columns:1fr 50px 1fr 50px 50px;gap:4px;"><select id="car_cam1Mode" title="Камера-регистратор"><option value="0">Выкл</option><option value="1">USB</option><option value="2">DVP</option><option value="3">WiFi</option></select><input type="number" id="car_cam1Pin" placeholder="Пин"><select id="car_cam2Mode" title="Камера заднего хода"><option value="0">Выкл</option><option value="1">USB</option><option value="2">DVP</option><option value="3">WiFi</option></select><input type="number" id="car_cam2Pin" placeholder="Пин"><input type="number" id="car_cam2Fps" min="1" max="30" placeholder="30"></div>
    <label>Приборка: Схема / Скин / Источники (Скор / RPM / Бак)</label>
    <div style="display:grid;grid-template-columns:repeat(5,1fr);gap:4px;"><select id="car_dashLayout" title="Компоновка экранов"><option value="0">2-1-2</option><option value="1">1-3-1</option></select><select id="car_dashSkin" title="Скин приборки"><option value="0">Класс.</option><option value="1">Спорт</option><option value="2">Night</option><option value="3">EV</option></select><select id="car_srcSpeed" title="Источник скорости"><option value="0">ДСА</option><option value="1">CAN</option><option value="2">GPS</option></select><select id="car_srcRpm" title="Источник оборотов"><option value="0">Холл</option><option value="1">CAN</option></select><select id="car_srcFuel" title="Источник бака"><option value="0">ДУТ</option><option value="1">CAN</option></select></div>
    <label>Шина приборки (MOSI / SCLK / DC / BL) и 5 экранов:</label>
    <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;"><input type="number" id="car_dashMosi" placeholder="MOSI"><input type="number" id="car_dashSclk" placeholder="SCLK"><input type="number" id="car_dashDc" placeholder="DC"><input type="number" id="car_dashBl" placeholder="BL"></div>${scrRows}`;
}
function toggleEvMode(v){const ev=(v=='1');document.getElementById('ice_fuel_blk').style.display=ev?'none':'block';document.getElementById('ev_brain_blk').style.display=ev?'block':'none';}
initCarUi();finishCarUi();initBusAndRelays();loadCfg();refreshState();setInterval(refreshState,2500);

</script></body></html>
)rawliteral";
String jsonEsc(const String &s) {
  String out = s; out.replace("\\", "\\\\"); out.replace("\"", "\\\""); out.replace("\n", " "); return out;
}
void initWebServer() {
  if (cfg.guestPortalEnabled) {
    captiveDns.start(53, "*", WiFi.softAPIP());
    captiveDnsActive = true;
  }
  server.on("/", HTTP_GET, []() {
    if (!isAdminUnlocked()) { server.sendHeader("Location", "/guest"); server.send(302, "text/plain", ""); return; }
    server.send_P(200, "text/html", INDEX_HTML);
  });
  server.on("/guest", HTTP_GET, []() {
    String h = "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Гостевой шлюз LoRa</title><style>body{font-family:sans-serif;background:#0f172a;color:#e2e8f0;padding:14px;max-width:440px;margin:auto}input,button{width:100%;box-sizing:border-box;padding:10px;margin-top:8px;border-radius:6px;border:1px solid #334155;background:#1e293b;color:#fff}button{background:#0284c7;font-weight:700}</style></head><body>";
    h += "<h3>Гостевой радиошлюз Meshtastic</h3><div style='font-size:12px;color:#94a3b8;background:#1e293b;padding:8px;border-radius:6px;'>1. Введите имя и телефон для доступа в эфир.<br>2. Фиксируются: имя, телефон, MAC, параметры устройства и текст сообщений.<br>3. Запрещены спам, реклама и нарушение законов РФ.</div>";
    h += "<input id='gn' maxlength='16' placeholder='Представьтесь (2..16 симв.)'><input id='gp' placeholder='Телефон (+7-900-000-00-00)'><label style='display:flex;gap:8px;margin-top:8px;font-size:12px;'><input type='checkbox' id='ga' style='width:18px;margin:0' onchange='gb.disabled=!this.checked'>Согласен с условиями и передачей данных</label>";
    h += "<input id='gm' maxlength='140' placeholder='Сообщение в общий канал...'><button id='gb' disabled onclick='sendG()'>Подключиться и отправить</button><div id='gs' style='margin-top:8px;color:#4ade80;font-size:13px'></div>";
    h += "<script>function sendG(){fetch('/api/guest_send',{method:'POST',body:new URLSearchParams({n:gn.value,p:gp.value,m:gm.value,ua:navigator.userAgent,scr:screen.width+'x'+screen.height})}).then(r=>r.text()).then(t=>{gs.innerText=t;gm.value='';});}</script></body></html>";
    server.send(200, "text/html; charset=utf-8", h);
  });
  server.on("/api/guest_send", HTTP_POST, []() {
    if (millis() - lastGuestMsgMs < 30000UL) { server.send(429, "text/plain; charset=utf-8", "Пауза антиспам 30 сек"); return; }
    String nm = server.arg("n"); nm.trim(); nm.replace("<", ""); nm.replace(">", "");
    String norm = "", phFull = normalizeRuPhone(server.arg("p"), norm);
    String msg = server.arg("m"); msg.trim();
    if (nm.length() < 2 || phFull.length() == 0 || msg.length() == 0) { server.send(400, "text/plain; charset=utf-8", "Проверьте имя, номер РФ и текст"); return; }
    lastGuestMsgMs = millis();
    String airTxt = "(" + String(cfg.nodeShortName) + ")(гость:" + nm + "): " + msg;
    writeAuditRecord(getNowTimeHM() + " | " + nm + " | " + phFull + " | IP:" + server.client().remoteIP().toString() + " | UA:" + server.arg("ua") + " | SCR:" + server.arg("scr") + " | MSG:" + msg);
    addChatMessage("Гость:" + nm, msg, false);
    sendLoraTextMessage(airTxt, "broadcast");
    server.send(200, "text/plain; charset=utf-8", "Отправлено в эфир!");
  });
  server.onNotFound([]() {
    if (cfg.guestPortalEnabled) { server.sendHeader("Location", "http://10.1.1"); server.send(302, "text/plain", ""); }
    else server.send(404, "text/plain", "404");
  });
  server.on("/ble_pult.html", HTTP_GET, []() {
    server.sendHeader("Content-Disposition", "attachment; filename=\"ble_pult.html\"");
    String h = "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Mesh + NTP + AI BLE</title>";
    h += "<style>body{font-family:sans-serif;background:#0f172a;color:#e2e8f0;margin:0;padding:12px}h2{margin:0 0 10px;color:#38bdf8;font-size:19px}.tabs{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:10px}.tab{background:#1e293b;border:1px solid #334155;color:#cbd5e1;padding:7px 12px;border-radius:6px;cursor:pointer;font-size:13px}.tab.active{background:#0284c7;color:#fff;border-color:#38bdf8;font-weight:600}.panel{display:none;background:#1e293b;border:1px solid #334155;border-radius:8px;padding:12px}.panel.active{display:block}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(240px,1fr));gap:10px}.card{background:#0f172a;border:1px solid #334155;border-radius:6px;padding:10px}.card h4{margin:0 0 8px;color:#7dd3fc;font-size:14px;border-bottom:1px solid #1e293b;padding-bottom:4px}input,select{width:100%;box-sizing:border-box;background:#1e293b;border:1px solid #475569;color:#f8fafc;padding:6px 8px;border-radius:4px;margin-top:4px;font-size:13px}button{background:#0284c7;color:#fff;border:none;padding:8px 12px;border-radius:5px;cursor:pointer;font-size:13px;font-weight:600;margin:6px 4px 0 0}button.sec{background:#334155}button.warn{background:#d97706}button.ok{background:#059669}.box{height:170px;overflow-y:auto;background:#0f172a;border:1px solid #334155;padding:8px;border-radius:5px;font-size:12px;margin-bottom:6px}table{width:100%;border-collapse:collapse;font-size:12px}th,td{border-bottom:1px solid #334155;padding:5px 4px;text-align:left}</style></head><body>";
    h += "<h2>Mesh + NTP + AI (BLE Пульт) <button class='ok' style='margin:0 0 0 8px' onclick='conn()'>Подключить BLE</button> <span id='st' style='font-size:13px;color:#f87171'>Откл</span></h2>";
    h += "<div class='tabs'><button class='tab active' onclick='tb(0)'>Обзор и Чат</button><button class='tab' onclick='tb(1)'>Управление и Экран</button><button class='tab' onclick='tb(2)'>Радио 2.4G / Wi-Fi / Logs</button></div>";
    h += "<div class='panel active' id='p0'><div class='grid'><div class='card'><h4>Время и GPS</h4><div>Время: <b id='t_v' style='font-size:17px'>--:--:--</b></div><div style='font-size:12px;color:#94a3b8;margin-top:4px'>Спутники: <b id='s_v'>0</b> | Точность: <b id='a_v'>--</b></div></div>";
    h += "<div class='card'><h4>Погода и Эфир</h4><div>Дом: <b id='in_v'>--</b> (<span id='ine_v'>--</span>)</div><div style='margin-top:4px'>Улица: <b id='out_v'>--</b> (<span id='oute_v'>--</span>)</div><div style='font-size:12px;color:#38bdf8;margin-top:4px'>LoRa RX/TX: <b id='l_v'>0/0</b></div></div>";
    h += "<div class='card'><h4>Быстрые действия</h4><button class='ok' onclick=\"send('scan')\">Поиск нод</button><button class='sec' onclick=\"send('next')\">След. слайд</button><button class='warn' onclick=\"send('wake')\">Джарвис</button><button class='sec' id='r1_b' onclick=\"send('r1')\">Реле 1</button><button class='sec' id='r2_b' onclick=\"send('r2')\">Реле 2</button></div></div>";
    h += "<div class='grid' style='margin-top:10px'><div class='card'><h4>Чат LoRa / Mesh</h4><div class='box' id='ch_b'></div><div style='display:flex;gap:6px'><select id='to_s' style='width:140px'><option value='broadcast'>Общий канал</option></select><input id='msg_i' placeholder='Сообщение в эфир...'><button onclick='sMsg()'>В Эфир</button></div></div>";
    h += "<div class='card'><h4>Активные ноды</h4><table><thead><tr><th>Имя</th><th>ID</th><th>Канал</th><th>Показания</th><th>RSSI</th></tr></thead><tbody id='nd_t'></tbody></table></div></div></div>";
    h += "<div class='panel' id='p1'><div class='grid'><div class='card'><h4>Экран и Кнопка PRG</h4><label>Яркость OLED (5..255)</label><input type='range' min='5' max='255' value='200' onchange=\"send('br '+this.value)\"><button class='sec' onclick=\"send('car')\">Карусель А / Р</button><button class='sec' onclick=\"send('inv')\">Инверсия цвета</button><button class='sec' onclick=\"send('alm')\">Будильник Вкл/Выкл</button></div>";
    h += "<div class='card'><h4>Таймер (сек)</h4><input type='number' id='tm_i' value='300' placeholder='Секунды'><button class='ok' onclick=\"send('tmr '+document.getElementById('tm_i').value)\">Старт таймера</button><button class='sec' onclick=\"send('tmr 0')\">Стоп</button></div></div></div>";
    h += "<div class='panel' id='p2'><div class='grid'><div class='card'><h4>Режим 2.4 ГГц и Wi-Fi</h4><button class='ok' onclick=\"send('mode 0')\">0 - Включить Wi-Fi</button><button class='warn' onclick=\"send('mode 2')\">2 - ВЫКЛ 2.4G (Чистый LoRa)</button><button class='sec' onclick=\"send('reboot')\">Перезагрузка</button><input id='wf_s' placeholder='SSID роутера'><input id='wf_p' type='password' placeholder='Пароль Wi-Fi'><button class='ok' onclick=\"send('wifi '+document.getElementById('wf_s').value+' '+document.getElementById('wf_p').value)\">Сохранить Wi-Fi</button></div>";
    h += "<div class='card'><h4>Системный журнал (Logs) <button class='sec' style='margin:0 0 0 6px;padding:4px 8px' onclick='cpLg()'>Копия</button><button class='sec' style='margin:0 0 0 4px;padding:4px 8px' onclick=\"lg={};rLg();send('clrlog')\">Очистить</button></h4><div class='box' id='lg_b' style='font-family:monospace;font-size:12px;height:220px'></div></div></div></div>";
    h += "<script>let rx,tx,b='',nd={},ch={},lg={};function tb(n){document.querySelectorAll('.tab').forEach((t,i)=>t.classList.toggle('active',i===n));document.querySelectorAll('.panel').forEach((p,i)=>p.classList.toggle('active',i===n));}";
    h += "function rNd(){const a=Object.values(nd);document.getElementById('nd_t').innerHTML=a.map(x=>`<tr><td><b>${x.nm}</b></td><td>${x.id}</td><td>${x.v}</td><td>${x.t} / ${x.h}</td><td>${x.rs}</td></tr>`).join('');const s=document.getElementById('to_s'),v=s.value;s.innerHTML='<option value=\"broadcast\">Общий канал</option>'+a.map(x=>`<option value=\"${x.id}\">ЛС: ${x.nm}</option>`).join('');if([...s.options].some(o=>o.value===v))s.value=v;}";
    h += "function rCh(){const e=document.getElementById('ch_b');e.innerHTML=Object.keys(ch).sort((a,b)=>a-b).map(k=>`<div><b>[${ch[k].tm}] ${ch[k].s}:</b> ${ch[k].m}</div>`).join('');e.scrollTop=e.scrollHeight;}";
    h += "function rLg(){const e=document.getElementById('lg_b'),esc=v=>String(v).replace(/&/g,'&amp;').replace(/</g,'&lt;');e.innerHTML=Object.keys(lg).sort((a,b)=>a-b).map(k=>lg[k].split(' | ').map(p=>(p.startsWith('(DIAG:')||p.startsWith('(CFG:'))?`<div style='margin-left:140px;font-size:10px;color:#94a3b8'>${esc(p)}</div>`:`<div>${esc(p)}</div>`).join('')).join('');e.scrollTop=e.scrollHeight;}";
    h += "function cpLg(){const t=document.createElement('textarea');t.value=Object.keys(lg).sort((a,b)=>a-b).map(k=>lg[k].replace(/ \\| /g,'\\n   ')).join('\\n');document.body.appendChild(t);t.select();document.execCommand('copy');document.body.removeChild(t);}";
    h += "function onL(s){try{const d=JSON.parse(s);if(d.tp==='st'){document.getElementById('t_v').innerText=d.t;document.getElementById('s_v').innerText=d.sat;document.getElementById('a_v').innerText=d.acc;document.getElementById('in_v').innerText=d.in;document.getElementById('ine_v').innerText=d.ine;document.getElementById('out_v').innerText=d.out;document.getElementById('oute_v').innerText=d.oute;document.getElementById('l_v').innerText=d.lrx+'/'+d.ltx;document.getElementById('r1_b').innerText='Реле 1: '+(d.r1?'ON':'OFF');document.getElementById('r2_b').innerText='Реле 2: '+(d.r2?'ON':'OFF');}else if(d.tp==='nd'){nd[d.id]=d;rNd();}else if(d.tp==='ch'){ch[d.i]=d;rCh();}else if(d.tp==='lg'){lg[d.i]=d.v;rLg();}}catch(e){}}";
    h += "async function conn(){const d=await navigator.bluetooth.requestDevice({filters:[{services:['6e400001-b5a3-f393-e0a9-e50e24dcca9e']}]}),s=await d.gatt.connect(),v=await s.getPrimaryService('6e400001-b5a3-f393-e0a9-e50e24dcca9e');rx=await v.getCharacteristic('6e400002-b5a3-f393-e0a9-e50e24dcca9e');tx=await v.getCharacteristic('6e400003-b5a3-f393-e0a9-e50e24dcca9e');await tx.startNotifications();tx.addEventListener('characteristicvaluechanged',e=>{b+=new TextDecoder().decode(e.target.value);let n;while((n=b.indexOf('\\n'))>=0){onL(b.slice(0,n));b=b.slice(n+1);}});document.getElementById('st').innerText='Подключено';document.getElementById('st').style.color='#4ade80';}";
    h += "async function send(c){if(rx)await rx.writeValueWithoutResponse(new TextEncoder().encode(c+'\\n'));}function sMsg(){const i=document.getElementById('msg_i'),t=i.value.trim(),to=document.getElementById('to_s').value;if(!t)return;i.value='';send(to==='broadcast'?('chat '+t):('dm '+to+' '+t));}</script></body></html>";
    server.send(200, "text/html; charset=utf-8", h);
  });
  server.on("/api/config", HTTP_GET, []() {
    String j = "{";
    j += "\"radio24Mode\":" + String(cfg.radio24Mode) + ",\"wifiTxPower\":" + String(cfg.wifiTxPower) + ",\"wifiLongRange\":" + String(cfg.wifiLongRange ? 1 : 0) + ",\"manualCarousel\":" + String(cfg.manualCarousel ? 1 : 0) + ",\"wifiSsid\":\"" + jsonEsc(cfg.wifiSsid) + "\",\"wifiPass\":\"" + jsonEsc(cfg.wifiPass) + "\",";
    j += "\"ntpPool\":\"" + jsonEsc(cfg.ntpPool) + "\",\"gmtOffsetSec\":" + String(cfg.gmtOffsetSec) + ",\"ntpServerEnabled\":" + String(cfg.ntpServerEnabled ? 1 : 0) + ",\"imperialUnits\":" + String(cfg.imperialUnits ? 1 : 0) + ",";
    j += "\"mascotEmotion\":" + String(cfg.mascotEmotion) + ",\"mascotPhrase\":\"" + jsonEsc(cfg.mascotPhrase) + "\",\"buzzerPin\":" + String(cfg.buzzerPin) + ",\"alarmEnabled\":" + String(cfg.alarmEnabled ? 1 : 0) + ",\"alarmHour\":" + String(cfg.alarmHour) + ",\"alarmMin\":" + String(cfg.alarmMin) + ",\"alarmDaysMask\":" + String(cfg.alarmDaysMask) + ",\"alarmText\":\"" + jsonEsc(cfg.alarmText) + "\",";
    j += "\"aiGatewayEnabled\":" + String(cfg.aiGatewayEnabled ? 1 : 0) + ",\"pcHostIp\":\"" + jsonEsc(cfg.pcHostIp) + "\",\"aiName\":\"" + jsonEsc(cfg.aiName) + "\",\"koboldPort\":" + String(cfg.koboldPort) + ",\"bridgePort\":" + String(cfg.bridgePort) + ",\"forwardLoraToVoice\":" + String(cfg.forwardLoraToVoice ? 1 : 0) + ",\"relay1Pin\":" + String(cfg.relay1Pin) + ",\"relay1Name\":\"" + jsonEsc(cfg.relay1Name) + "\",\"relay2Pin\":" + String(cfg.relay2Pin) + ",\"relay2Name\":\"" + jsonEsc(cfg.relay2Name) + "\",";
    j += "\"gpsEnabled\":" + String(cfg.gpsEnabled ? 1 : 0) + ",\"gpsPwrPin\":" + String(cfg.gpsPwrPin) + ",\"gpsRxPin\":" + String(cfg.gpsRxPin) + ",\"gpsTxPin\":" + String(cfg.gpsTxPin) + ",\"coordSource\":" + String(cfg.coordSource) + ",\"fixedLat\":" + String(cfg.fixedLat, 8) + ",\"fixedLon\":" + String(cfg.fixedLon, 8) + ",\"fixedAlt\":" + String((int)cfg.fixedAlt) + ",";
    j += "\"sensorBaroModel\":" + String(cfg.sensorBaroModel) + ",\"sensorHumModel\":" + String(cfg.sensorHumModel) + ",\"sensorLightModel\":" + String(cfg.sensorLightModel) + ",\"sensorLightPin\":" + String(cfg.sensorLightPin) + ",\"sensorWindModel\":" + String(cfg.sensorWindModel) + ",\"sensorWindPin\":" + String(cfg.sensorWindPin) + ",\"sensorLiqModel\":" + String(cfg.sensorLiqModel) + ",\"sensorLiqPin1\":" + String(cfg.sensorLiqPin1) + ",\"sensorLiqPin2\":" + String(cfg.sensorLiqPin2) + ",\"tankEmptyCm\":" + String(cfg.tankEmptyCm) + ",\"sensorDs18Pin\":" + String(cfg.sensorDs18Pin) + ",\"tempOffset\":" + String(cfg.tempOffset, 1) + ",\"sensorSdaPin\":" + String(cfg.sensorSdaPin) + ",\"sensorSclPin\":" + String(cfg.sensorSclPin) + ",";
    j += "\"loraEnabled\":" + String(cfg.loraEnabled ? 1 : 0) + ",\"loraTxEnabled\":" + String(cfg.loraTxEnabled ? 1 : 0) + ",\"loraUseLdo\":" + String(cfg.loraUseLdo ? 1 : 0) + ",\"loraFreq\":" + String(cfg.loraFreq, 3) + ",\"loraFreqOffset\":" + String(cfg.loraFreqOffset, 1) + ",\"loraChanNum\":" + String(cfg.loraChanNum) + ",\"loraCustomModem\":" + String(cfg.loraCustomModem ? 1 : 0) + ",\"loraModemPreset\":" + String(cfg.loraModemPreset) + ",\"loraBw\":" + String((int)cfg.loraBw) + ",\"loraSf\":" + String(cfg.loraSf) + ",\"loraCr\":" + String(cfg.loraCr) + ",\"loraRole\":" + String(cfg.loraRole) + ",\"loraRebroadcast\":" + String(cfg.loraRebroadcast) + ",\"loraHopLimit\":" + String(cfg.loraHopLimit) + ",\"loraBeaconSec\":" + String(cfg.loraBeaconSec) + ",\"loraPosSec\":" + String(cfg.loraPosSec) + ",\"loraUnlicensed\":" + String(cfg.loraUnlicensed ? 1 : 0) + ",\"loraOkToMqtt\":" + String(cfg.loraOkToMqtt ? 1 : 0) + ",\"loraChanUplink\":" + String(cfg.loraChanUplink ? 1 : 0) + ",\"loraChanDownlink\":" + String(cfg.loraChanDownlink ? 1 : 0) + ",\"loraTxPower\":" + String(cfg.loraTxPower) + ",\"loraTcxo\":" + String(cfg.loraTcxo) + ",\"loraRxBoost\":" + String(cfg.loraRxBoost) + ",\"loraLdro\":" + String(cfg.loraLdro) + ",";
    j += "\"loraCsPin\":" + String(cfg.loraCsPin) + ",\"loraDio1Pin\":" + String(cfg.loraDio1Pin) + ",\"loraRstPin\":" + String(cfg.loraRstPin) + ",\"loraBusyPin\":" + String(cfg.loraBusyPin) + ",\"loraSckPin\":" + String(cfg.loraSckPin) + ",\"loraMisoPin\":" + String(cfg.loraMisoPin) + ",\"loraMosiPin\":" + String(cfg.loraMosiPin) + ",\"loraFemPwrPin\":" + String(cfg.loraFemPwrPin) + ",\"loraFemCsdPin\":" + String(cfg.loraFemCsdPin) + ",\"loraFemRxPin\":" + String(cfg.loraFemRxPin) + ",\"loraFemTxPin\":" + String(cfg.loraFemTxPin) + ",\"loraVextPin\":" + String(cfg.loraVextPin) + ",\"nodeShortName\":\"" + jsonEsc(cfg.nodeShortName) + "\",\"nodeLongName\":\"" + jsonEsc(cfg.nodeLongName) + "\",\"loraChanName\":\"" + jsonEsc(cfg.loraChanName) + "\",\"loraChanPsk\":\"" + jsonEsc(cfg.loraChanPsk) + "\",\"loraPrivKey\":\"" + jsonEsc(cfg.loraPrivKey) + "\",\"loraPubKey\":\"" + jsonEsc(cfg.loraPubKey) + "\",\"loraAllowLegacyDm\":" + String(cfg.loraAllowLegacyDm ? 1 : 0) + ",";
    j += "\"mqttEnabled\":" + String(cfg.mqttEnabled ? 1 : 0) + ",\"mqttServer\":\"" + jsonEsc(cfg.mqttServer) + "\",\"mqttPort\":" + String(cfg.mqttPort) + ",\"mqttUser\":\"" + jsonEsc(cfg.mqttUser) + "\",\"mqttPass\":\"" + jsonEsc(cfg.mqttPass) + "\",\"mqttTopic\":\"" + jsonEsc(cfg.mqttTopic) + "\",\"mqttBridgeLora\":" + String(cfg.mqttBridgeLora ? 1 : 0) + ",";
    j += "\"internalOledEnabled\":" + String(cfg.internalOledEnabled ? 1 : 0) + ",\"internalOledMirror\":" + String(cfg.internalOledMirror ? 1 : 0) + ",\"internalOledBrightness\":" + String(cfg.internalOledBrightness) + ",\"nightDimPct\":" + String(cfg.nightDimPct) + ",\"extDispBus\":" + String(cfg.extDispBus) + ",\"extDispChip\":" + String(cfg.extDispChip) + ",\"extDispW\":" + String(cfg.extDispW) + ",\"extDispH\":" + String(cfg.extDispH) + ",\"extDispBrightness\":" + String(cfg.extDispBrightness) + ",\"extDispSdaMosi\":" + String(cfg.extDispSdaMosi) + ",\"extDispSclSclk\":" + String(cfg.extDispSclSclk) + ",\"extDispCs\":" + String(cfg.extDispCs) + ",\"extDispDc\":" + String(cfg.extDispDc) + ",\"extDispRst\":" + String(cfg.extDispRst) + ",\"extDispBl\":" + String(cfg.extDispBl) + ",";
    j += "\"btnPin\":" + String(cfg.btnPin) + ",\"launcherBtnPin\":" + String(cfg.launcherBtnPin) + ",\"launcherScreenEnabled\":" + String(cfg.launcherScreenEnabled ? 1 : 0) + ",\"touchType\":" + String(cfg.touchType) + ",\"touchPin1\":" + String(cfg.touchPin1) + ",\"touchPin2\":" + String(cfg.touchPin2) + ",\"touchPin3\":" + String(cfg.touchPin3) + ",\"touchPin4\":" + String(cfg.touchPin4) + ",\"touchRot\":" + String(cfg.touchRot) + ",\"carouselSec\":" + String(cfg.carouselSec) + ",\"faceScreenEnabled\":" + String(cfg.faceScreenEnabled ? 1 : 0) + ",\"statusScreenEnabled\":" + String(cfg.statusScreenEnabled ? 1 : 0) + ",\"clockScreenEnabled\":" + String(cfg.clockScreenEnabled ? 1 : 0) + ",\"ntpScreenEnabled\":" + String(cfg.ntpScreenEnabled ? 1 : 0) + ",\"chatScreenEnabled\":" + String(cfg.chatScreenEnabled ? 1 : 0) + ",\"calScreenEnabled\":" + String(cfg.calScreenEnabled ? 1 : 0) + ",";
    j += "\"ledLoraPin\":" + String(cfg.ledLoraPin) + ",\"ledTimerPin\":" + String(cfg.ledTimerPin) + ",\"ledTempPin\":" + String(cfg.ledTempPin) + ",\"ledAlarmPin\":" + String(cfg.ledAlarmPin) + ",\"ledNet24Pin\":" + String(cfg.ledNet24Pin) + ",\"ledGpsPin\":" + String(cfg.ledGpsPin) + ",\"ledMqttPin\":" + String(cfg.ledMqttPin) + ",\"rgbMode\":" + String(cfg.rgbMode) + ",\"rgbRPin\":" + String(cfg.rgbRPin) + ",\"rgbGPin\":" + String(cfg.rgbGPin) + ",\"rgbBPin\":" + String(cfg.rgbBPin) + ",";
    j += "\"usbDetectPin\":" + String(cfg.usbDetectPin) + ",\"solarAdcPin\":" + String(cfg.solarAdcPin) + ",\"solarMaxV\":" + String(cfg.solarMaxV, 1) + ",\"batAdcPin\":" + String(cfg.batAdcPin) + ",\"batDivMult\":" + String(cfg.batDivMult, 2) + ",\"ledNormPct\":" + String(cfg.ledNormPct) + ",\"ledErrPct\":" + String(cfg.ledErrPct) + ",";
    j += "\"analogClockScreenEnabled\":" + String(cfg.analogClockScreenEnabled ? 1 : 0) + ",\"analogSecHand\":" + String(cfg.analogSecHand ? 1 : 0) + ",\"analogShape\":" + String(cfg.analogShape) + ",\"analogBoxPos\":" + String(cfg.analogBoxPos) + ",\"analogTopFmt\":" + String(cfg.analogTopFmt) + ",\"analogBotFmt\":" + String(cfg.analogBotFmt) + ",\"analogLeftFmt\":" + String(cfg.analogLeftFmt) + ",\"analogRightFmt\":" + String(cfg.analogRightFmt) + ",\"matrixStatusScreenEnabled\":" + String(cfg.matrixStatusScreenEnabled ? 1 : 0) + ",\"mapScreenEnabled\":" + String(cfg.mapScreenEnabled ? 1 : 0) + ",\"radarScreenEnabled\":" + String(cfg.radarScreenEnabled ? 1 : 0) + ",\"radarScaleM\":" + String(cfg.radarScaleM) + ",\"radarFilter\":" + String(cfg.radarFilter) + ",";
    j += "\"compassModel\":" + String(cfg.compassModel) + ",\"magDeclination\":" + String(cfg.magDeclination, 1) + ",\"magMountOffset\":" + String(cfg.magMountOffset) + ",\"extBatEnabled\":" + String(cfg.extBatEnabled ? 1 : 0) + ",\"extBatAdcPin\":" + String(cfg.extBatAdcPin) + ",\"extBatDivMult\":" + String(cfg.extBatDivMult, 2) + ",\"uiLang\":" + String(cfg.uiLang) + ",\"enabledModulesMask\":" + String(cfg.enabledModulesMask) + ",";
    j += "\"car\":{\"powerType\":" + String(cfg.car.powerType) + ",\"canMode\":" + String(cfg.car.canMode) + ",\"canPin1\":" + String(cfg.car.canPin1) + ",\"canPin2\":" + String(cfg.car.canPin2) + ",\"canSpeed\":" + String(cfg.car.canSpeed) + ",\"tempEngPin\":" + String(cfg.car.tempEngPin) + ",\"tempCabPin\":" + String(cfg.car.tempCabPin) + ",\"rpmPin\":" + String(cfg.car.rpmPin) + ",\"cylCount\":" + String(cfg.car.cylCount) + ",\"speedPin\":" + String(cfg.car.speedPin) + ",\"speedPpm\":" + String(cfg.car.speedPpm) + ",\"fuelPin\":" + String(cfg.car.fuelPin) + ",\"fuelMode\":" + String(cfg.car.fuelMode) + ",\"fuelTankL\":" + String(cfg.car.fuelTankL) + ",\"fuelBaseL100\":" + String(cfg.car.fuelBaseL100, 1) + ",\"fuelR0\":" + String(cfg.car.fuelR0) + ",\"fuelR50\":" + String(cfg.car.fuelR50) + ",\"fuelR100\":" + String(cfg.car.fuelR100) + ",\"fuelFlapMotPin\":" + String(cfg.car.fuelFlapMotPin) + ",\"fuelFlapSwPin\":" + String(cfg.car.fuelFlapSwPin) + ",\"pAccPin\":" + String(cfg.car.pAccPin) + ",\"pIgnPin\":" + String(cfg.car.pIgnPin) + ",\"pBatPin\":" + String(cfg.car.pBatPin) + ",\"pGenPin\":" + String(cfg.car.pGenPin) + ",\"pPcPin\":" + String(cfg.car.pPcPin) + ",\"pHub5vPin\":" + String(cfg.car.pHub5vPin) + ",\"pDivMult\":" + String(cfg.car.pDivMult, 2) + ",\"pGenThr\":" + String(cfg.car.pGenThr, 1) + ",\"starterLockPin\":" + String(cfg.car.starterLockPin) + ",\"sirenPin\":" + String(cfg.car.sirenPin) + ",\"drlPin\":" + String(cfg.car.drlPin) + ",\"rfidCsPin\":" + String(cfg.car.rfidCsPin) + ",\"rfidIrqPin\":" + String(cfg.car.rfidIrqPin) + ",\"rfidUids\":\"" + jsonEsc(cfg.car.rfidUids) + "\",\"remoteMode\":" + String(cfg.car.remoteMode) + ",\"remotePin\":" + String(cfg.car.remotePin) + ",\"remoteMac\":\"" + jsonEsc(cfg.car.remoteMac) + "\",\"remotePass\":\"" + jsonEsc(cfg.car.remotePass) + "\",\"remoteParanoid\":" + String(cfg.car.remoteParanoid ? 1 : 0) + ",\"doorSwMode\":" + String(cfg.car.doorSwMode) + ",\"doorFlPin\":" + String(cfg.car.doorFlPin) + ",\"doorFrPin\":" + String(cfg.car.doorFrPin) + ",\"doorRlPin\":" + String(cfg.car.doorRlPin) + ",\"doorRrPin\":" + String(cfg.car.doorRrPin) + ",\"hoodSwPin\":" + String(cfg.car.hoodSwPin) + ",\"trunkSwPin\":" + String(cfg.car.trunkSwPin) + ",\"trunkMotPin\":" + String(cfg.car.trunkMotPin) + ",\"hoodMotPin\":" + String(cfg.car.hoodMotPin) + ",\"czType\":" + String(cfg.car.czType) + ",\"czOpenPin\":" + String(cfg.car.czOpenPin) + ",\"czClosePin\":" + String(cfg.car.czClosePin) + ",\"czStatPin\":" + String(cfg.car.czStatPin) + ",\"cz5wPin\":" + String(cfg.car.cz5wPin) + ",\"seatDrvPin\":" + String(cfg.car.seatDrvPin) + ",\"seatPasPin\":" + String(cfg.car.seatPasPin) + ",\"beltDrvPin\":" + String(cfg.car.beltDrvPin) + ",\"beltPasPin\":" + String(cfg.car.beltPasPin) + ",\"liqOilPin\":" + String(cfg.car.liqOilPin) + ",\"liqCoolPin\":" + String(cfg.car.liqCoolPin) + ",\"liqWashPin\":" + String(cfg.car.liqWashPin) + ",\"revSwPin\":" + String(cfg.car.revSwPin) + ",\"sonarTrigPin\":" + String(cfg.car.sonarTrigPin) + ",\"sonarEchoPin\":" + String(cfg.car.sonarEchoPin) + ",\"buzCabPin\":" + String(cfg.car.buzCabPin) + ",\"buzRevPin\":" + String(cfg.car.buzRevPin) + ",\"cam1Mode\":" + String(cfg.car.cam1Mode) + ",\"cam1Pin\":" + String(cfg.car.cam1Pin) + ",\"cam2Mode\":" + String(cfg.car.cam2Mode) + ",\"cam2Pin\":" + String(cfg.car.cam2Pin) + ",\"cam2Fps\":" + String(cfg.car.cam2Fps) + ",\"evGas1Pin\":" + String(cfg.car.evGas1Pin) + ",\"evGas2Pin\":" + String(cfg.car.evGas2Pin) + ",\"evPwmPin\":" + String(cfg.car.evPwmPin) + ",\"evBrakePin\":" + String(cfg.car.evBrakePin) + ",\"evPrndPin\":" + String(cfg.car.evPrndPin) + ",\"evContPrePin\":" + String(cfg.car.evContPrePin) + ",\"evContMainPin\":" + String(cfg.car.evContMainPin) + ",\"evDcdcPin\":" + String(cfg.car.evDcdcPin) + ",\"evPumpPin\":" + String(cfg.car.evPumpPin) + ",\"evChgLockPin\":" + String(cfg.car.evChgLockPin) + ",\"dashRole\":" + String(cfg.car.dashRole) + ",\"dashSkin\":" + String(cfg.car.dashSkin) + ",\"dashLayout\":" + String(cfg.car.dashLayout) + ",\"srcSpeed\":" + String(cfg.car.srcSpeed) + ",\"srcRpm\":" + String(cfg.car.srcRpm) + ",\"srcFuel\":" + String(cfg.car.srcFuel) + ",\"gearMode\":" + String(cfg.car.gearMode) + ",\"gearRPin\":" + String(cfg.car.gearRPin) + ",\"gearNPin\":" + String(cfg.car.gearNPin) + ",\"gear1Pin\":" + String(cfg.car.gear1Pin) + ",\"gear2Pin\":" + String(cfg.car.gear2Pin) + ",\"gear3Pin\":" + String(cfg.car.gear3Pin) + ",\"gear4Pin\":" + String(cfg.car.gear4Pin) + ",\"gear5Pin\":" + String(cfg.car.gear5Pin) + ",\"gear6Pin\":" + String(cfg.car.gear6Pin) + ",\"dashMosi\":" + String(cfg.car.dashMosi) + ",\"dashSclk\":" + String(cfg.car.dashSclk) + ",\"dashDc\":" + String(cfg.car.dashDc) + ",\"dashBl\":" + String(cfg.car.dashBl) + ",\"scrChip\":[" + String(cfg.car.scrChip[0]) + "," + String(cfg.car.scrChip[1]) + "," + String(cfg.car.scrChip[2]) + "," + String(cfg.car.scrChip[3]) + "," + String(cfg.car.scrChip[4]) + "],\"scrCs\":[" + String(cfg.car.scrCs[0]) + "," + String(cfg.car.scrCs[1]) + "," + String(cfg.car.scrCs[2]) + "," + String(cfg.car.scrCs[3]) + "," + String(cfg.car.scrCs[4]) + "],\"scrRole\":[" + String(cfg.car.scrRole[0]) + "," + String(cfg.car.scrRole[1]) + "," + String(cfg.car.scrRole[2]) + "," + String(cfg.car.scrRole[3]) + "," + String(cfg.car.scrRole[4]) + "]}}";
    server.send(200, "application/json", j);
  });
  server.on("/api/state", HTTP_GET, []() {
    state.unreadMeshMsg = false;
    time_t gpsLoc = (getCurrentGpsEpoch() > 0) ? (getCurrentGpsEpoch() + cfg.gmtOffsetSec) : 0;
    time_t netLoc = (getCurrentNetEpoch() > 0) ? (getCurrentNetEpoch() + cfg.gmtOffsetSec) : 0;
    time_t loraLoc = (getCurrentLoraEpoch() > 0) ? (getCurrentLoraEpoch() + cfg.gmtOffsetSec) : 0;
    time_t espLoc = getActiveLocalTime();
    String pwrStr = "USB:" + String(state.usbPresent ? "ON" : "OFF") + " | АКБ:" + (state.batPct >= 0 ? (String(state.batPct) + "% (" + String(state.batVolts, 2) + "V)" + (state.batCharging ? "⚡" : "")) : "--") + " | Solar:" + (state.solarPct >= 0 ? (String(state.solarPct) + "%") : "--");
    String taStr = "";
    if (state.timerRunning && state.timerRemainingSec > 0) {
      char tb[SZ_32]; snprintf(tb, sizeof(tb), "Таймер: %02lu:%02lu:%02lu", (unsigned long)(state.timerRemainingSec / 3600), (unsigned long)((state.timerRemainingSec % 3600) / 60), (unsigned long)(state.timerRemainingSec % 60));
      taStr = String(tb);
    }
    if (cfg.alarmEnabled) {
      char ab[SZ_32]; snprintf(ab, sizeof(ab), "Будильник: %02u:%02u", cfg.alarmHour, cfg.alarmMin);
     if (taStr.length() > 0) taStr += " | ";
      taStr += String(ab);
    }
    String homeStr = fmtTemp(state.homeTemp) + " / " + (isnan(state.homeHum) ? "--" : String(state.homeHum, 0) + "%");
    String netStr = fmtTemp(state.netTemp) + " / " + (isnan(state.netHum) ? "--" : String(state.netHum, 0) + "%");
    String wSpdStr = isnan(state.netWindSpeed) ? "null" : String(state.netWindSpeed, 1);
    bool aiAlive = state.pcOnline || (state.lastAiPollMs > 0 && millis() - state.lastAiPollMs < 45000UL);
    String hdgStr = state.headingValid ? String(state.curHeadingDeg, 1) : "-1";
    String j = "{\"gpsTime\":\"" + formatTimeHMS(gpsLoc) + "\",\"netTime\":\"" + formatTimeHMS(netLoc) + "\",\"loraTime\":\"" + formatTimeHMS(loraLoc) + "\",\"espTime\":\"" + formatTimeHMS(espLoc) + "\",\"lat\":" + String(state.curLat, 8) + ",\"lon\":" + String(state.curLon, 8) + ",\"hdg\":" + hdgStr + ",\"mapSc\":" + String(cfg.mapSnapScaleM) + ",\"tAuto\":" + String(state.timeSrcAuto) + ",\"tMan\":" + String(state.timeSrcManual) + ",\"aiOn\":" + String(aiAlive ? 1 : 0) + ",\"mCar\":" + String(cfg.manualCarousel ? 1 : 0) + ",\"almEn\":" + String(cfg.alarmEnabled ? 1 : 0) + ",\"sats\":" + String(state.gpsSats) + ",\"acc\":\"" + fmtDist(state.accuracyMeters) + "\",\"pwrStr\":\"" + jsonEsc(pwrStr) + "\",\"taStr\":\"" + jsonEsc(taStr) + "\",\"homeStr\":\"" + jsonEsc(homeStr) + "\",\"netStr\":\"" + jsonEsc(netStr) + "\",\"wCode\":" + String(state.netWeatherCode) + ",\"wSpd\":" + wSpdStr + ",\"wDir\":" + String(state.netWindDir) + ",\"ip\":\"" + state.ipAddress + "\",\"mqtt\":" + String(state.mqttConnected ? 1 : 0) + ",\"r1\":" + String(state.relay1State ? 1 : 0) + ",\"r2\":" + String(state.relay2State ? 1 : 0) + ",\"lrx\":" + String(state.loraRxCount) + ",\"ltx\":" + String(state.loraTxCount) + ",\"ldbg\":\"" + jsonEsc(state.loraDebug) + "\",\"chat\":[";
    for (size_t i = 0; i < state.chatHistory.size(); i++) { if (i > 0) j += ","; const auto &m = state.chatHistory.at(i); j += "{\"t\":\"" + m.timeStr + "\",\"s\":\"" + jsonEsc(m.sender) + "\",\"txt\":\"" + jsonEsc(m.text) + "\",\"v\":" + String(m.viaMask) + "}"; }
    j += "],\"nodes\":[";
    for (size_t i = 0; i < state.loraNodes.size(); i++) { if (i > 0) j += ","; const auto &n = state.loraNodes.at(i); String th = ""; if (!isnan(n.temp)) th += fmtTemp(n.temp); if (!isnan(n.hum)) th += String(th.length() ? " | " : "") + String(n.hum, 0) + "%"; if (!isnan(n.press)) th += String(th.length() ? " | " : "") + fmtPress(n.press); if (!isnan(n.light)) th += String(th.length() ? " | " : "") + String((int)n.light) + "lx"; if (!isnan(n.wind)) th += String(th.length() ? " | " : "") + String(n.wind, 1) + "м/с"; if (!isnan(n.liquid)) th += String(th.length() ? " | " : "") + "Ур:" + String((int)n.liquid) + "%"; if (n.batPct >= 0) th += String(th.length() ? " | " : "") + "АКБ:" + String(n.batPct) + "%"; if (th.length() == 0) th = "--"; unsigned long agoSec = (millis() >= n.lastSeen) ? ((millis() - n.lastSeen) / 1000UL) : 0; j += "{\"id\":\"" + jsonEsc(n.id) + "\",\"name\":\"" + jsonEsc(n.shortName) + "\",\"lname\":\"" + jsonEsc(n.longName.length() > 0 ? n.longName : n.shortName) + "\",\"alias\":\"" + jsonEsc(n.aliasName) + "\",\"via\":\"" + n.via + "\",\"th\":\"" + jsonEsc(th) + "\",\"rssi\":" + String(n.rssi) + ",\"snr\":" + String(n.snr, 1) + ",\"bat\":" + String(n.batPct) + ",\"bv\":" + String(n.batVolts, 2) + ",\"lat\":" + String(n.lat, 5) + ",\"lon\":" + String(n.lon, 5) + ",\"pki\":" + String(n.hasPubKey ? 1 : 0) + ",\"hid\":" + String(n.isHidden ? 1 : 0) + ",\"ago\":" + String(agoSec) + ",\"sel\":" + String(n.selectedForScreen ? 1 : 0) + ",\"zn\":" + String(n.zoneTag) + ",\"br\":" + String(n.bridgeMode) + "}"; }
    j += "],\"rxLog\":[";
    for (size_t i = 0; i < state.loraRxLog.size(); i++) { if (i > 0) j += ","; j += "\"" + jsonEsc(state.loraRxLog.at(i)) + "\""; }
    j += "],\"txLog\":[";
    for (size_t i = 0; i < state.loraTxLog.size(); i++) { if (i > 0) j += ","; j += "\"" + jsonEsc(state.loraTxLog.at(i)) + "\""; }
    j += "]}";
    server.send(200, "application/json; charset=utf-8", j);
  });
  server.on("/api/clear_log", HTTP_GET, []() { state.loraRxLog.clear(); state.loraTxLog.clear(); server.send(200, "text/plain", "OK"); });
  server.on("/api/syslogs", HTTP_GET, []() { String out = "=== SYS INFO: IP=" + state.ipAddress + " | FreeHeap=" + String(ESP.getFreeHeap()) + " | LoRaRX=" + String(state.loraRxCount) + " LoRaTX=" + String(state.loraTxCount) + " ===\n"; for (size_t i = 0; i < state.sysLogs.size(); i++) out += state.sysLogs.at(i) + "\n"; server.send(200, "text/plain; charset=utf-8", out); });
  server.on("/api/clear_syslogs", HTTP_GET, []() { state.sysLogs.clear(); rtcSavedLogCnt = 0; prefs.begin("mesh_ai_hub", false); prefs.remove("l_logs"); prefs.end(); server.send(200, "text/plain", "OK"); });
  server.on("/api/save", HTTP_POST, []() {
    if (server.hasArg("radio24Mode")) cfg.radio24Mode = server.arg("radio24Mode").toInt();
    if (server.hasArg("wifiTxPower")) cfg.wifiTxPower = server.arg("wifiTxPower").toInt();
    if (server.hasArg("wifiLongRange")) cfg.wifiLongRange = (server.arg("wifiLongRange") == "1");
    if (server.hasArg("manualCarousel")) cfg.manualCarousel = (server.arg("manualCarousel") == "1");
    if (server.hasArg("wifiSsid")) strlcpy(cfg.wifiSsid, server.arg("wifiSsid").c_str(), sizeof(cfg.wifiSsid));
    if (server.hasArg("wifiPass")) strlcpy(cfg.wifiPass, server.arg("wifiPass").c_str(), sizeof(cfg.wifiPass));
    if (server.hasArg("ntpPool")) strlcpy(cfg.ntpPool, server.arg("ntpPool").c_str(), sizeof(cfg.ntpPool));
    if (server.hasArg("gmtOffsetSec")) cfg.gmtOffsetSec = server.arg("gmtOffsetSec").toInt();
    if (server.hasArg("ntpServerEnabled")) cfg.ntpServerEnabled = (server.arg("ntpServerEnabled") == "1");
    if (server.hasArg("imperialUnits")) cfg.imperialUnits = (server.arg("imperialUnits") == "1");
    if (server.hasArg("mascotEmotion")) cfg.mascotEmotion = server.arg("mascotEmotion").toInt();
    if (server.hasArg("mascotPhrase")) strlcpy(cfg.mascotPhrase, server.arg("mascotPhrase").c_str(), sizeof(cfg.mascotPhrase));
    if (server.hasArg("buzzerPin")) cfg.buzzerPin = server.arg("buzzerPin").toInt();
     if (server.hasArg("alarmEnabled")) cfg.alarmEnabled = (server.arg("alarmEnabled") == "1");
    if (server.hasArg("alarmHour")) cfg.alarmHour = server.arg("alarmHour").toInt();
    if (server.hasArg("alarmMin")) cfg.alarmMin = server.arg("alarmMin").toInt();
    if (server.hasArg("alarmDaysMask")) cfg.alarmDaysMask = server.arg("alarmDaysMask").toInt();
    if (server.hasArg("alarmText")) strlcpy(cfg.alarmText, server.arg("alarmText").c_str(), sizeof(cfg.alarmText));
   if (server.hasArg("aiGatewayEnabled")) cfg.aiGatewayEnabled = (server.arg("aiGatewayEnabled") == "1");
    if (server.hasArg("pcHostIp")) strlcpy(cfg.pcHostIp, server.arg("pcHostIp").c_str(), sizeof(cfg.pcHostIp));
    if (server.hasArg("aiName")) strlcpy(cfg.aiName, server.arg("aiName").c_str(), sizeof(cfg.aiName));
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
    if (server.hasArg("fixedAlt")) { cfg.fixedAlt = server.arg("fixedAlt").toFloat(); state.curAlt = cfg.fixedAlt; }
    if (server.hasArg("sensorBaroModel")) cfg.sensorBaroModel = server.arg("sensorBaroModel").toInt();
    if (server.hasArg("sensorHumModel")) cfg.sensorHumModel = server.arg("sensorHumModel").toInt();
    if (server.hasArg("sensorLightModel")) cfg.sensorLightModel = server.arg("sensorLightModel").toInt();
    if (server.hasArg("sensorLightPin")) cfg.sensorLightPin = server.arg("sensorLightPin").toInt();
    if (server.hasArg("sensorWindModel")) cfg.sensorWindModel = server.arg("sensorWindModel").toInt();
    if (server.hasArg("sensorWindPin")) cfg.sensorWindPin = server.arg("sensorWindPin").toInt();
    if (server.hasArg("sensorLiqModel")) cfg.sensorLiqModel = server.arg("sensorLiqModel").toInt();
    if (server.hasArg("sensorLiqPin1")) cfg.sensorLiqPin1 = server.arg("sensorLiqPin1").toInt();
    if (server.hasArg("sensorLiqPin2")) cfg.sensorLiqPin2 = server.arg("sensorLiqPin2").toInt();
    if (server.hasArg("tankEmptyCm")) cfg.tankEmptyCm = server.arg("tankEmptyCm").toInt();
    if (server.hasArg("sensorDs18Pin")) cfg.sensorDs18Pin = server.arg("sensorDs18Pin").toInt();
    if (server.hasArg("tempOffset")) cfg.tempOffset = server.arg("tempOffset").toFloat();
    if (server.hasArg("sensorSdaPin")) cfg.sensorSdaPin = server.arg("sensorSdaPin").toInt();
    if (server.hasArg("sensorSclPin")) cfg.sensorSclPin = server.arg("sensorSclPin").toInt();
    if (server.hasArg("loraEnabled")) cfg.loraEnabled = (server.arg("loraEnabled") == "1");
    if (server.hasArg("loraTxEnabled")) cfg.loraTxEnabled = (server.arg("loraTxEnabled") == "1");
    if (server.hasArg("loraUseLdo")) cfg.loraUseLdo = (server.arg("loraUseLdo") == "1");
    if (server.hasArg("loraFreq")) { String f = server.arg("loraFreq"); f.replace(",", "."); cfg.loraFreq = f.toFloat(); }
    if (server.hasArg("loraFreqOffset")) { String fo = server.arg("loraFreqOffset"); fo.replace(",", "."); cfg.loraFreqOffset = fo.toFloat(); }
    if (server.hasArg("loraChanNum")) cfg.loraChanNum = server.arg("loraChanNum").toInt();
    if (server.hasArg("loraCustomModem")) cfg.loraCustomModem = (server.arg("loraCustomModem") == "1");
    if (server.hasArg("loraModemPreset")) cfg.loraModemPreset = server.arg("loraModemPreset").toInt();
    if (server.hasArg("loraBw")) cfg.loraBw = server.arg("loraBw").toFloat();
    if (server.hasArg("loraSf")) cfg.loraSf = server.arg("loraSf").toInt();
    if (server.hasArg("loraCr")) cfg.loraCr = server.arg("loraCr").toInt();
    if (server.hasArg("loraRole")) cfg.loraRole = server.arg("loraRole").toInt();
    if (server.hasArg("loraRebroadcast")) cfg.loraRebroadcast = server.arg("loraRebroadcast").toInt();
    if (server.hasArg("loraHopLimit")) cfg.loraHopLimit = server.arg("loraHopLimit").toInt();
    if (server.hasArg("loraBeaconSec")) cfg.loraBeaconSec = server.arg("loraBeaconSec").toInt();
    if (server.hasArg("loraPosSec")) cfg.loraPosSec = server.arg("loraPosSec").toInt();
    if (server.hasArg("loraUnlicensed")) cfg.loraUnlicensed = (server.arg("loraUnlicensed") == "1");
    if (server.hasArg("loraOkToMqtt")) cfg.loraOkToMqtt = (server.arg("loraOkToMqtt") == "1");
    if (server.hasArg("loraChanUplink")) cfg.loraChanUplink = (server.arg("loraChanUplink") == "1");
    if (server.hasArg("loraChanDownlink")) cfg.loraChanDownlink = (server.arg("loraChanDownlink") == "1");
    if (server.hasArg("loraTxPower")) cfg.loraTxPower = server.arg("loraTxPower").toInt();
    if (server.hasArg("loraTcxo")) cfg.loraTcxo = server.arg("loraTcxo").toInt();
    if (server.hasArg("loraRxBoost")) cfg.loraRxBoost = server.arg("loraRxBoost").toInt();
    if (server.hasArg("loraLdro")) cfg.loraLdro = server.arg("loraLdro").toInt();
    if (server.hasArg("loraCsPin")) cfg.loraCsPin = server.arg("loraCsPin").toInt();
    if (server.hasArg("loraDio1Pin")) cfg.loraDio1Pin = server.arg("loraDio1Pin").toInt();
    if (server.hasArg("loraRstPin")) cfg.loraRstPin = server.arg("loraRstPin").toInt();
    if (server.hasArg("loraBusyPin")) cfg.loraBusyPin = server.arg("loraBusyPin").toInt();
    if (server.hasArg("loraSckPin")) cfg.loraSckPin = server.arg("loraSckPin").toInt();
    if (server.hasArg("loraMisoPin")) cfg.loraMisoPin = server.arg("loraMisoPin").toInt();
    if (server.hasArg("loraMosiPin")) cfg.loraMosiPin = server.arg("loraMosiPin").toInt();
    if (server.hasArg("loraFemPwrPin")) cfg.loraFemPwrPin = server.arg("loraFemPwrPin").toInt();
    if (server.hasArg("loraFemCsdPin")) cfg.loraFemCsdPin = server.arg("loraFemCsdPin").toInt();
    if (server.hasArg("loraFemRxPin")) cfg.loraFemRxPin = server.arg("loraFemRxPin").toInt();
    if (server.hasArg("loraFemTxPin")) cfg.loraFemTxPin = server.arg("loraFemTxPin").toInt();
    if (server.hasArg("loraVextPin")) cfg.loraVextPin = server.arg("loraVextPin").toInt();
    if (server.hasArg("nodeShortName")) strlcpy(cfg.nodeShortName, server.arg("nodeShortName").c_str(), sizeof(cfg.nodeShortName));
    if (server.hasArg("nodeLongName")) strlcpy(cfg.nodeLongName, server.arg("nodeLongName").c_str(), sizeof(cfg.nodeLongName));
    if (server.hasArg("loraChanName")) strlcpy(cfg.loraChanName, server.arg("loraChanName").c_str(), sizeof(cfg.loraChanName));
    if (server.hasArg("loraChanPsk")) strlcpy(cfg.loraChanPsk, server.arg("loraChanPsk").c_str(), sizeof(cfg.loraChanPsk));      if (server.hasArg("loraPrivKey") && server.arg("loraPrivKey").length() >= 40) { strlcpy(cfg.loraPrivKey, server.arg("loraPrivKey").c_str(), sizeof(cfg.loraPrivKey)); ensureMeshPkiKeys(false); }
    if (server.hasArg("loraAllowLegacyDm")) cfg.loraAllowLegacyDm = (server.arg("loraAllowLegacyDm") == "1");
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
    if (server.hasArg("nightDimPct")) cfg.nightDimPct = server.arg("nightDimPct").toInt();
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
    if (server.hasArg("launcherBtnPin")) cfg.launcherBtnPin = server.arg("launcherBtnPin").toInt();
    if (server.hasArg("launcherScreenEnabled")) cfg.launcherScreenEnabled = (server.arg("launcherScreenEnabled") == "1");
    if (server.hasArg("touchType")) cfg.touchType = server.arg("touchType").toInt();
    if (server.hasArg("touchPin1")) cfg.touchPin1 = server.arg("touchPin1").toInt();
    if (server.hasArg("touchPin2")) cfg.touchPin2 = server.arg("touchPin2").toInt();
    if (server.hasArg("touchPin3")) cfg.touchPin3 = server.arg("touchPin3").toInt();
    if (server.hasArg("touchPin4")) cfg.touchPin4 = server.arg("touchPin4").toInt();
    if (server.hasArg("touchRot")) cfg.touchRot = server.arg("touchRot").toInt();
    if (server.hasArg("carouselSec")) cfg.carouselSec = server.arg("carouselSec").toInt();
    if (server.hasArg("faceScreenEnabled")) cfg.faceScreenEnabled = (server.arg("faceScreenEnabled") == "1");
    if (server.hasArg("statusScreenEnabled")) cfg.statusScreenEnabled = (server.arg("statusScreenEnabled") == "1");
    if (server.hasArg("clockScreenEnabled")) cfg.clockScreenEnabled = (server.arg("clockScreenEnabled") == "1");
    if (server.hasArg("ntpScreenEnabled")) cfg.ntpScreenEnabled = (server.arg("ntpScreenEnabled") == "1");
    if (server.hasArg("chatScreenEnabled")) cfg.chatScreenEnabled = (server.arg("chatScreenEnabled") == "1");
    if (server.hasArg("calScreenEnabled")) cfg.calScreenEnabled = (server.arg("calScreenEnabled") == "1");
    if (server.hasArg("ledLoraPin")) cfg.ledLoraPin = server.arg("ledLoraPin").toInt();
    if (server.hasArg("ledTimerPin")) cfg.ledTimerPin = server.arg("ledTimerPin").toInt();
    if (server.hasArg("ledTempPin")) cfg.ledTempPin = server.arg("ledTempPin").toInt();
    if (server.hasArg("ledAlarmPin")) cfg.ledAlarmPin = server.arg("ledAlarmPin").toInt();
    if (server.hasArg("ledNet24Pin")) cfg.ledNet24Pin = server.arg("ledNet24Pin").toInt();
    if (server.hasArg("ledGpsPin")) cfg.ledGpsPin = server.arg("ledGpsPin").toInt();
    if (server.hasArg("ledMqttPin")) cfg.ledMqttPin = server.arg("ledMqttPin").toInt();
    if (server.hasArg("rgbMode")) cfg.rgbMode = server.arg("rgbMode").toInt();
    if (server.hasArg("rgbRPin")) cfg.rgbRPin = server.arg("rgbRPin").toInt();
    if (server.hasArg("rgbGPin")) cfg.rgbGPin = server.arg("rgbGPin").toInt();
    if (server.hasArg("rgbBPin")) cfg.rgbBPin = server.arg("rgbBPin").toInt();
    if (server.hasArg("usbDetectPin")) cfg.usbDetectPin = server.arg("usbDetectPin").toInt();
    if (server.hasArg("solarAdcPin")) cfg.solarAdcPin = server.arg("solarAdcPin").toInt();
    if (server.hasArg("solarMaxV")) { String sv = server.arg("solarMaxV"); sv.replace(",", "."); cfg.solarMaxV = sv.toFloat(); }
    if (server.hasArg("batAdcPin")) cfg.batAdcPin = server.arg("batAdcPin").toInt();
    if (server.hasArg("batDivMult")) { String bv = server.arg("batDivMult"); bv.replace(",", "."); cfg.batDivMult = bv.toFloat(); }
    if (server.hasArg("ledNormPct")) cfg.ledNormPct = server.arg("ledNormPct").toInt();
    if (server.hasArg("ledErrPct")) cfg.ledErrPct = server.arg("ledErrPct").toInt();
    if (server.hasArg("uiLang")) cfg.uiLang = server.arg("uiLang").toInt();
    if (server.hasArg("apSsid")) strlcpy(cfg.apSsid, server.arg("apSsid").c_str(), sizeof(cfg.apSsid));
    if (server.hasArg("guestPortalEnabled")) cfg.guestPortalEnabled = (server.arg("guestPortalEnabled") == "1");
    if (server.hasArg("adminKey")) strlcpy(cfg.adminKey, server.arg("adminKey").c_str(), sizeof(cfg.adminKey));
    if (server.hasArg("adminRssiMin")) cfg.adminRssiMin = server.arg("adminRssiMin").toInt();
    if (server.hasArg("batProfile")) cfg.batProfile = server.arg("batProfile").toInt();
    if (server.hasArg("pca9685Enabled")) cfg.pca9685Enabled = (server.arg("pca9685Enabled") == "1");
    if (server.hasArg("mcp23017Enabled")) cfg.mcp23017Enabled = (server.arg("mcp23017Enabled") == "1");
    if (server.hasArg("ledWifiPin")) cfg.ledWifiPin = server.arg("ledWifiPin").toInt();
    if (server.hasArg("ledBlePin")) cfg.ledBlePin = server.arg("ledBlePin").toInt();
    if (server.hasArg("ledUsbPin")) cfg.ledUsbPin = server.arg("ledUsbPin").toInt();
    if (server.hasArg("ledChgPin")) cfg.ledChgPin = server.arg("ledChgPin").toInt();
    if (server.hasArg("ledBatPin")) cfg.ledBatPin = server.arg("ledBatPin").toInt();
    if (server.hasArg("ledAiPin")) cfg.ledAiPin = server.arg("ledAiPin").toInt();
    if (server.hasArg("ledNetPin")) cfg.ledNetPin = server.arg("ledNetPin").toInt();
    if (server.hasArg("intOledSleepMode")) cfg.intOledSleepMode = server.arg("intOledSleepMode").toInt();
    if (server.hasArg("weatherZone")) cfg.weatherZone = server.arg("weatherZone").toInt();
    if (server.hasArg("i2sBclkPin")) cfg.i2sBclkPin = server.arg("i2sBclkPin").toInt();
    if (server.hasArg("i2sLrcPin")) cfg.i2sLrcPin = server.arg("i2sLrcPin").toInt();
    if (server.hasArg("i2sDinPin")) cfg.i2sDinPin = server.arg("i2sDinPin").toInt();
    if (server.hasArg("audioVolPct")) cfg.audioVolPct = server.arg("audioVolPct").toInt();
    if (server.hasArg("sdCsPin")) cfg.sdCsPin = server.arg("sdCsPin").toInt();
    if (server.hasArg("analogClockScreenEnabled")) cfg.analogClockScreenEnabled = (server.arg("analogClockScreenEnabled") == "1");
    if (server.hasArg("analogSecHand")) cfg.analogSecHand = (server.arg("analogSecHand") == "1");
    if (server.hasArg("analogShape")) cfg.analogShape = server.arg("analogShape").toInt();
    if (server.hasArg("analogBoxPos")) cfg.analogBoxPos = server.arg("analogBoxPos").toInt();
    if (server.hasArg("analogTopFmt")) cfg.analogTopFmt = server.arg("analogTopFmt").toInt();
    if (server.hasArg("analogBotFmt")) cfg.analogBotFmt = server.arg("analogBotFmt").toInt();
    if (server.hasArg("analogLeftFmt")) cfg.analogLeftFmt = server.arg("analogLeftFmt").toInt();
    if (server.hasArg("analogRightFmt")) cfg.analogRightFmt = server.arg("analogRightFmt").toInt();
    if (server.hasArg("radarFilter")) cfg.radarFilter = server.arg("radarFilter").toInt();
    if (server.hasArg("matrixStatusScreenEnabled")) cfg.matrixStatusScreenEnabled = (server.arg("matrixStatusScreenEnabled") == "1");
    if (server.hasArg("mapScreenEnabled")) cfg.mapScreenEnabled = (server.arg("mapScreenEnabled") == "1");
    if (server.hasArg("radarScreenEnabled")) cfg.radarScreenEnabled = (server.arg("radarScreenEnabled") == "1");
    if (server.hasArg("radarScaleM")) cfg.radarScaleM = server.arg("radarScaleM").toInt();
    if (server.hasArg("compassModel")) cfg.compassModel = server.arg("compassModel").toInt();
    if (server.hasArg("magDeclination")) { String md = server.arg("magDeclination"); md.replace(",", "."); cfg.magDeclination = md.toFloat(); }
    if (server.hasArg("magMountOffset")) cfg.magMountOffset = server.arg("magMountOffset").toInt();
    if (server.hasArg("extBatEnabled")) cfg.extBatEnabled = (server.arg("extBatEnabled") == "1");
    if (server.hasArg("extBatAdcPin")) cfg.extBatAdcPin = server.arg("extBatAdcPin").toInt();
    if (server.hasArg("extBatDivMult")) { String em = server.arg("extBatDivMult"); em.replace(",", "."); cfg.extBatDivMult = em.toFloat(); }
    if (server.hasArg("enabledModulesMask")) cfg.enabledModulesMask = server.arg("enabledModulesMask").toInt();
    if (server.hasArg("car_powerType")) cfg.car.powerType = server.arg("car_powerType").toInt();
    if (server.hasArg("car_canMode")) cfg.car.canMode = server.arg("car_canMode").toInt();
    if (server.hasArg("car_canPin1")) cfg.car.canPin1 = server.arg("car_canPin1").toInt();
    if (server.hasArg("car_canPin2")) cfg.car.canPin2 = server.arg("car_canPin2").toInt();
    if (server.hasArg("car_canSpeed")) cfg.car.canSpeed = server.arg("car_canSpeed").toInt();
    if (server.hasArg("car_tempEngPin")) cfg.car.tempEngPin = server.arg("car_tempEngPin").toInt();
    if (server.hasArg("car_tempCabPin")) cfg.car.tempCabPin = server.arg("car_tempCabPin").toInt();
    if (server.hasArg("car_rpmPin")) cfg.car.rpmPin = server.arg("car_rpmPin").toInt();
    if (server.hasArg("car_cylCount")) cfg.car.cylCount = server.arg("car_cylCount").toInt();
    if (server.hasArg("car_speedPin")) cfg.car.speedPin = server.arg("car_speedPin").toInt();
    if (server.hasArg("car_speedPpm")) cfg.car.speedPpm = server.arg("car_speedPpm").toInt();
    if (server.hasArg("car_fuelPin")) cfg.car.fuelPin = server.arg("car_fuelPin").toInt();
    if (server.hasArg("car_fuelMode")) cfg.car.fuelMode = server.arg("car_fuelMode").toInt();
    if (server.hasArg("car_fuelTankL")) cfg.car.fuelTankL = server.arg("car_fuelTankL").toInt();
    if (server.hasArg("car_fuelBaseL100")) cfg.car.fuelBaseL100 = server.arg("car_fuelBaseL100").toFloat();
    if (server.hasArg("car_fuelR0")) cfg.car.fuelR0 = server.arg("car_fuelR0").toInt();
    if (server.hasArg("car_fuelR50")) cfg.car.fuelR50 = server.arg("car_fuelR50").toInt();
    if (server.hasArg("car_fuelR100")) cfg.car.fuelR100 = server.arg("car_fuelR100").toInt();
    if (server.hasArg("car_fuelFlapMotPin")) cfg.car.fuelFlapMotPin = server.arg("car_fuelFlapMotPin").toInt();
    if (server.hasArg("car_fuelFlapSwPin")) cfg.car.fuelFlapSwPin = server.arg("car_fuelFlapSwPin").toInt();
    if (server.hasArg("car_pAccPin")) cfg.car.pAccPin = server.arg("car_pAccPin").toInt();
    if (server.hasArg("car_pIgnPin")) cfg.car.pIgnPin = server.arg("car_pIgnPin").toInt();
    if (server.hasArg("car_pBatPin")) cfg.car.pBatPin = server.arg("car_pBatPin").toInt();
    if (server.hasArg("car_pGenPin")) cfg.car.pGenPin = server.arg("car_pGenPin").toInt();
    if (server.hasArg("car_pPcPin")) cfg.car.pPcPin = server.arg("car_pPcPin").toInt();
    if (server.hasArg("car_pHub5vPin")) cfg.car.pHub5vPin = server.arg("car_pHub5vPin").toInt();
    if (server.hasArg("car_pDivMult")) cfg.car.pDivMult = server.arg("car_pDivMult").toFloat();
    if (server.hasArg("car_pGenThr")) cfg.car.pGenThr = server.arg("car_pGenThr").toFloat();
    if (server.hasArg("car_starterLockPin")) cfg.car.starterLockPin = server.arg("car_starterLockPin").toInt();
    if (server.hasArg("car_sirenPin")) cfg.car.sirenPin = server.arg("car_sirenPin").toInt();
    if (server.hasArg("car_drlPin")) cfg.car.drlPin = server.arg("car_drlPin").toInt();
    if (server.hasArg("car_rfidCsPin")) cfg.car.rfidCsPin = server.arg("car_rfidCsPin").toInt();
    if (server.hasArg("car_rfidIrqPin")) cfg.car.rfidIrqPin = server.arg("car_rfidIrqPin").toInt();
    if (server.hasArg("car_rfidUids")) strlcpy(cfg.car.rfidUids, server.arg("car_rfidUids").c_str(), SZ_128);
    if (server.hasArg("car_remoteMode")) cfg.car.remoteMode = server.arg("car_remoteMode").toInt();
    if (server.hasArg("car_remotePin")) cfg.car.remotePin = server.arg("car_remotePin").toInt();
    if (server.hasArg("car_remoteMac")) strlcpy(cfg.car.remoteMac, server.arg("car_remoteMac").c_str(), SZ_32);
    if (server.hasArg("car_remotePass")) strlcpy(cfg.car.remotePass, server.arg("car_remotePass").c_str(), SZ_32);
    if (server.hasArg("car_remoteParanoid")) cfg.car.remoteParanoid = (server.arg("car_remoteParanoid") == "1");
    if (server.hasArg("car_doorSwMode")) cfg.car.doorSwMode = server.arg("car_doorSwMode").toInt();
    if (server.hasArg("car_doorFlPin")) cfg.car.doorFlPin = server.arg("car_doorFlPin").toInt();
    if (server.hasArg("car_doorFrPin")) cfg.car.doorFrPin = server.arg("car_doorFrPin").toInt();
    if (server.hasArg("car_doorRlPin")) cfg.car.doorRlPin = server.arg("car_doorRlPin").toInt();
    if (server.hasArg("car_doorRrPin")) cfg.car.doorRrPin = server.arg("car_doorRrPin").toInt();
    if (server.hasArg("car_hoodSwPin")) cfg.car.hoodSwPin = server.arg("car_hoodSwPin").toInt();
    if (server.hasArg("car_trunkSwPin")) cfg.car.trunkSwPin = server.arg("car_trunkSwPin").toInt();
    if (server.hasArg("car_trunkMotPin")) cfg.car.trunkMotPin = server.arg("car_trunkMotPin").toInt();
    if (server.hasArg("car_hoodMotPin")) cfg.car.hoodMotPin = server.arg("car_hoodMotPin").toInt();
    if (server.hasArg("car_czType")) cfg.car.czType = server.arg("car_czType").toInt();
    if (server.hasArg("car_czOpenPin")) cfg.car.czOpenPin = server.arg("car_czOpenPin").toInt();
    if (server.hasArg("car_czClosePin")) cfg.car.czClosePin = server.arg("car_czClosePin").toInt();
    if (server.hasArg("car_czStatPin")) cfg.car.czStatPin = server.arg("car_czStatPin").toInt();
    if (server.hasArg("car_cz5wPin")) cfg.car.cz5wPin = server.arg("car_cz5wPin").toInt();
    if (server.hasArg("car_seatDrvPin")) cfg.car.seatDrvPin = server.arg("car_seatDrvPin").toInt();
    if (server.hasArg("car_seatPasPin")) cfg.car.seatPasPin = server.arg("car_seatPasPin").toInt();
    if (server.hasArg("car_beltDrvPin")) cfg.car.beltDrvPin = server.arg("car_beltDrvPin").toInt();
    if (server.hasArg("car_beltPasPin")) cfg.car.beltPasPin = server.arg("car_beltPasPin").toInt();
    if (server.hasArg("car_liqOilPin")) cfg.car.liqOilPin = server.arg("car_liqOilPin").toInt();
    if (server.hasArg("car_liqCoolPin")) cfg.car.liqCoolPin = server.arg("car_liqCoolPin").toInt();
    if (server.hasArg("car_liqWashPin")) cfg.car.liqWashPin = server.arg("car_liqWashPin").toInt();
    if (server.hasArg("car_revSwPin")) cfg.car.revSwPin = server.arg("car_revSwPin").toInt();
    if (server.hasArg("car_sonarTrigPin")) cfg.car.sonarTrigPin = server.arg("car_sonarTrigPin").toInt();
    if (server.hasArg("car_sonarEchoPin")) cfg.car.sonarEchoPin = server.arg("car_sonarEchoPin").toInt();
    if (server.hasArg("car_buzCabPin")) cfg.car.buzCabPin = server.arg("car_buzCabPin").toInt();
    if (server.hasArg("car_buzRevPin")) cfg.car.buzRevPin = server.arg("car_buzRevPin").toInt();
    if (server.hasArg("car_cam1Mode")) cfg.car.cam1Mode = server.arg("car_cam1Mode").toInt();
    if (server.hasArg("car_cam1Pin")) cfg.car.cam1Pin = server.arg("car_cam1Pin").toInt();
    if (server.hasArg("car_cam2Mode")) cfg.car.cam2Mode = server.arg("car_cam2Mode").toInt();
    if (server.hasArg("car_cam2Pin")) cfg.car.cam2Pin = server.arg("car_cam2Pin").toInt();
    if (server.hasArg("car_cam2Fps")) cfg.car.cam2Fps = server.arg("car_cam2Fps").toInt();
    if (server.hasArg("car_dashRole")) cfg.car.dashRole = server.arg("car_dashRole").toInt();
    if (server.hasArg("car_dashSkin")) cfg.car.dashSkin = server.arg("car_dashSkin").toInt();
    if (server.hasArg("car_dashLayout")) cfg.car.dashLayout = server.arg("car_dashLayout").toInt();
    if (server.hasArg("car_gearMode")) cfg.car.gearMode = server.arg("car_gearMode").toInt();
    if (server.hasArg("car_gearRPin")) cfg.car.gearRPin = server.arg("car_gearRPin").toInt();
    if (server.hasArg("car_gearNPin")) cfg.car.gearNPin = server.arg("car_gearNPin").toInt();
    if (server.hasArg("car_gear1Pin")) cfg.car.gear1Pin = server.arg("car_gear1Pin").toInt();
    if (server.hasArg("car_gear2Pin")) cfg.car.gear2Pin = server.arg("car_gear2Pin").toInt();
    if (server.hasArg("car_gear3Pin")) cfg.car.gear3Pin = server.arg("car_gear3Pin").toInt();
    if (server.hasArg("car_gear4Pin")) cfg.car.gear4Pin = server.arg("car_gear4Pin").toInt();
    if (server.hasArg("car_gear5Pin")) cfg.car.gear5Pin = server.arg("car_gear5Pin").toInt();
    if (server.hasArg("car_gear6Pin")) cfg.car.gear6Pin = server.arg("car_gear6Pin").toInt();
    if (server.hasArg("car_dashMosi")) cfg.car.dashMosi = server.arg("car_dashMosi").toInt();
    if (server.hasArg("car_dashSclk")) cfg.car.dashSclk = server.arg("car_dashSclk").toInt();
    if (server.hasArg("car_dashDc")) cfg.car.dashDc = server.arg("car_dashDc").toInt();
    if (server.hasArg("car_dashBl")) cfg.car.dashBl = server.arg("car_dashBl").toInt();
    for (int i = 0; i < 5; i++) {
      String is = String(i + 1);
      if (server.hasArg("car_scrChip_" + is)) cfg.car.scrChip[i] = server.arg("car_scrChip_" + is).toInt();
      if (server.hasArg("car_scrCs_" + is)) cfg.car.scrCs[i] = server.arg("car_scrCs_" + is).toInt();
      if (server.hasArg("car_scrRole_" + is)) cfg.car.scrRole[i] = server.arg("car_scrRole_" + is).toInt();
    }
    if (server.hasArg("car_srcSpeed")) cfg.car.srcSpeed = server.arg("car_srcSpeed").toInt();
    if (server.hasArg("car_srcRpm")) cfg.car.srcRpm = server.arg("car_srcRpm").toInt();
    if (server.hasArg("car_srcFuel")) cfg.car.srcFuel = server.arg("car_srcFuel").toInt();
    if (server.hasArg("car_evGas1Pin")) cfg.car.evGas1Pin = server.arg("car_evGas1Pin").toInt();
    if (server.hasArg("car_evGas2Pin")) cfg.car.evGas2Pin = server.arg("car_evGas2Pin").toInt();
    if (server.hasArg("car_evPwmPin")) cfg.car.evPwmPin = server.arg("car_evPwmPin").toInt();
    if (server.hasArg("car_evBrakePin")) cfg.car.evBrakePin = server.arg("car_evBrakePin").toInt();
    if (server.hasArg("car_evPrndPin")) cfg.car.evPrndPin = server.arg("car_evPrndPin").toInt();
    if (server.hasArg("car_evContPrePin")) cfg.car.evContPrePin = server.arg("car_evContPrePin").toInt();
    if (server.hasArg("car_evContMainPin")) cfg.car.evContMainPin = server.arg("car_evContMainPin").toInt();
    if (server.hasArg("car_evDcdcPin")) cfg.car.evDcdcPin = server.arg("car_evDcdcPin").toInt();
    if (server.hasArg("car_evPumpPin")) cfg.car.evPumpPin = server.arg("car_evPumpPin").toInt();
    if (server.hasArg("car_evChgLockPin")) cfg.car.evChgLockPin = server.arg("car_evChgLockPin").toInt();
    for (int i = 0; i < 8; i++) {
      String is = String(i);
      if (server.hasArg("rl_p" + is)) cfg.relayPins[i] = server.arg("rl_p" + is).toInt();
      if (server.hasArg("rl_n" + is)) strlcpy(cfg.relayNames[i], server.arg("rl_n" + is).c_str(), SZ_16);
      if (server.hasArg("rl_m" + is)) cfg.relayModes[i] = server.arg("rl_m" + is).toInt();
      if (server.hasArg("rl_i" + is)) cfg.relayInv[i] = (server.arg("rl_i" + is) == "1");
    }
    saveConfig();
    server.send(200, "text/plain", "OK");
    state.rebootAtMs = millis() + 800UL;
  });
  server.on("/api/brightness", HTTP_GET, []() {
    if (server.hasArg("int")) cfg.internalOledBrightness = server.arg("int").toInt();
    if (server.hasArg("ext")) cfg.extDispBrightness = server.arg("ext").toInt();
    if (server.hasArg("ln")) cfg.ledNormPct = server.arg("ln").toInt();
    if (server.hasArg("le")) cfg.ledErrPct = server.arg("le").toInt();
    if (server.hasArg("nd")) cfg.nightDimPct = server.arg("nd").toInt();
    state.brightnessDirty = true; server.send(200, "text/plain", "OK");
  });
  server.on("/api/scan_nodes", HTTP_GET, []() { triggerNodeScan(); server.send(200, "text/plain", "OK"); });
  server.on("/api/next_slide", HTTP_GET, []() { state.nextSlideRequested = true; server.send(200, "text/plain", "OK"); });
  server.on("/api/wake_ai", HTTP_GET, []() { triggerJarvisWake(); server.send(200, "text/plain", "OK"); });
  server.on("/api/relay", HTTP_GET, []() { int id = server.arg("id").toInt(); if (id == 1) setRelayState(1, !state.relay1State); else if (id == 2) setRelayState(2, !state.relay2State); server.send(200, "text/plain", "OK"); });
  server.on("/api/timer", HTTP_GET, []() { uint32_t sec = server.arg("sec").toInt(); if (sec > 0) startTimerSec(sec); else stopTimer(); server.send(200, "text/plain", "OK"); });
   server.on("/api/node_sel", HTTP_GET, []() {
    String id = server.arg("id"); id.trim();
    bool sel = (server.arg("sel") == "1");
    bool found = false;
    for (auto &n : state.loraNodes) {
      if (n.id == id) { n.selectedForScreen = sel; found = true; }
    }
    if (!found && sel && id.length() > 1) {
      LoraNodeData nd; nd.id = id; nd.shortName = id.substring(id.length() > 4 ? id.length() - 4 : 0);
      nd.selectedForScreen = true; state.loraNodes.push_back(nd);
    }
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
    if (server.hasArg("voice")) {
      state.voiceListening = (server.arg("voice") == "1");
      state.voiceActiveUntil = millis() + 8000;
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/sensor_push", HTTP_GET, []() {
    String mac = server.hasArg("mac") ? server.arg("mac") : server.client().remoteIP().toString();
    mac.trim();
    mac.toUpperCase();
    String ipStr = server.client().remoteIP().toString();
    float t = server.hasArg("t") ? server.arg("t").toFloat() : NAN;
    float h = server.hasArg("h") ? server.arg("h").toFloat() : NAN;
    float p = server.hasArg("p") ? server.arg("p").toFloat() : NAN;
    float w = server.hasArg("w") ? server.arg("w").toFloat() : NAN;
    float l = server.hasArg("l") ? server.arg("l").toFloat() : NAN;
    float liq = server.hasArg("liq") ? server.arg("liq").toFloat() : NAN;
    int rssi = server.hasArg("rssi") ? server.arg("rssi").toInt() : 0;
    upsertLoraNode(mac, ipStr, "IP", t, h, p, rssi, 0.0f, "IP " + ipStr, false, w, l, liq);
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/gen_keys", HTTP_GET, []() {
    ensureMeshPkiKeys(true);
    server.send(200, "application/json", "{\"priv\":\"" + jsonEsc(cfg.loraPrivKey) + "\",\"pub\":\"" + jsonEsc(cfg.loraPubKey) + "\"}");
  });
  server.on("/api/wifi_scan", HTTP_GET, []() {
    int n = WiFi.scanNetworks(); String j = "[";
    for (int i = 0; i < n; i++) { if (i > 0) j += ","; j += "{\"s\":\"" + jsonEsc(WiFi.SSID(i)) + "\",\"r\":" + String(WiFi.RSSI(i)) + ",\"e\":" + String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? 1 : 0) + "}"; }
    WiFi.scanDelete(); server.send(200, "application/json", j + "]");
  });
  server.on("/api/wifi_list", HTTP_GET, []() {
    String cur = getSavedWifiRaw(), j = "["; int p = 0; bool first = true;
    while (p < (int)cur.length()) { int nl = cur.indexOf('\n', p); String ln = (nl >= 0) ? cur.substring(p, nl) : cur.substring(p); int tab = ln.indexOf('\t'); if (tab > 0) { if (!first) j += ","; j += "\"" + jsonEsc(ln.substring(0, tab)) + "\""; first = false; } if (nl < 0) break; else p = nl + 1; }
    server.send(200, "application/json", j + "]");
  });
  server.on("/api/wifi_del", HTTP_GET, []() { if (server.hasArg("s")) deleteWifiEntry(server.arg("s")); server.send(200, "text/plain", "OK"); });
  server.on("/api/wifi_wps", HTTP_GET, []() { extern void startWpsPbc(); startWpsPbc(); server.send(200, "text/plain", state.wpsStatus); });
  server.on("/api/wifi_wps_st", HTTP_GET, []() { server.send(200, "application/json", "{\"act\":" + String(state.wpsActive ? 1 : 0) + ",\"st\":\"" + jsonEsc(state.wpsStatus) + "\",\"p\":\"" + jsonEsc(state.wpsFoundPass) + "\"}"); });
  server.on("/api/map_tile", HTTP_POST, []() {
    String hx = server.arg("plain");
    if (hx.length() >= 736 && LittleFS.begin(true)) {
      if (!LittleFS.exists("/maps")) LittleFS.mkdir("/maps");
      File mf = LittleFS.open("/maps/tile.bin", FILE_WRITE);
      if (mf) {
        size_t bLen = hx.length() / 2;
        for (size_t i = 0; i < bLen; i++) {
          uint8_t b = (uint8_t)strtoul(hx.substring(i * 2, i * 2 + 2).c_str(), nullptr, 16);
          mf.write(&b, 1);
        }
        mf.close();
      }
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/map_snap", HTTP_GET, []() {
    if (server.hasArg("lat")) { cfg.mapSnapLat = server.arg("lat").toDouble(); cfg.fixedLat = cfg.mapSnapLat; if (!state.gpsHasFix) state.curLat = cfg.fixedLat; }
    if (server.hasArg("lon")) { cfg.mapSnapLon = server.arg("lon").toDouble(); cfg.fixedLon = cfg.mapSnapLon; if (!state.gpsHasFix) state.curLon = cfg.fixedLon; }
    if (server.hasArg("sc")) cfg.mapSnapScaleM = server.arg("sc").toInt();
    saveConfig(); server.send(200, "text/plain", "OK");
  });
  server.on("/api/tft_crop", HTTP_GET, []() {
    if (server.hasArg("x")) cfg.tftCropX = server.arg("x").toInt();
    if (server.hasArg("y")) cfg.tftCropY = server.arg("y").toInt();
    if (server.hasArg("w")) cfg.tftCropW = server.arg("w").toInt();
    if (server.hasArg("h")) cfg.tftCropH = server.arg("h").toInt();
    if (server.hasArg("z")) cfg.tftZoomPct = server.arg("z").toInt();
    state.tftCalibUntilMs = millis() + 30000UL;
    server.send(200, "text/plain", "OK");
  });

   server.on("/api/led_test", HTTP_GET, []() { startAllLedsTest(); server.send(200, "text/plain", "OK"); });
  server.on("/api/lang", HTTP_GET, []() { if (server.hasArg("v")) { cfg.uiLang = server.arg("v").toInt(); saveConfig(); } server.send(200, "text/plain", "OK"); });
  server.on("/api/time_sync", HTTP_GET, []() {
    uint8_t src = server.arg("src").toInt();
    if (src == 1 && getCurrentGpsEpoch() > 0) { state.netEpoch = getCurrentGpsEpoch(); state.lastNetSyncMs = millis(); state.timeSrcManual = 1; }
    else if (src == 2) { syncInternetNtp(); state.timeSrcManual = 2; }
    else if (src == 3 && getCurrentLoraEpoch() > 0) { state.netEpoch = getCurrentLoraEpoch(); state.lastNetSyncMs = millis(); state.timeSrcManual = 3; }
    else if (src == 4 && server.hasArg("utc")) { state.netEpoch = (time_t)server.arg("utc").toInt(); state.lastNetSyncMs = millis(); state.timeSrcManual = 4; }
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/node_query", HTTP_GET, []() {
    if (server.hasArg("id") && server.hasArg("q")) sendNodeLiveQuery(server.arg("id"), server.arg("q").toInt());
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/ai_poll", HTTP_GET, []() {
    state.lastAiPollMs = millis(); state.pcOnline = true;
    String ask = state.pendingAiAsk; state.pendingAiAsk = "";
    server.send(200, "application/json; charset=utf-8", "{\"ai_ask\":\"" + jsonEsc(ask) + "\"}");
  });
   server.on("/api/ai_reply", HTTP_POST, []() {
    handleAiBridgeReply(server.arg("ai_name"), server.arg("ai_say"));
    server.send(200, "text/plain", "OK");
  });
   server.on("/api/fs_list", HTTP_GET, []() {
    String drv = server.hasArg("drv") ? server.arg("drv") : "lfs";
    String dir = server.hasArg("dir") ? server.arg("dir") : "/";
    server.send(200, "application/json", getStorageDirJson(drv, dir));
  });
  server.on("/api/fs_get", HTTP_GET, []() {
    String drv = server.hasArg("drv") ? server.arg("drv") : "lfs";
    String fn = server.arg("f"); if (!fn.startsWith("/")) fn = "/" + fn;
    fs::FS *fs = getDiskFs(drv);
    if (!fs || !fs->exists(fn)) { server.send(404, "text/plain", "Not found"); return; }
    String ct = fn.endsWith(".js") ? "application/javascript" : (fn.endsWith(".css") ? "text/css" : "text/plain; charset=utf-8");
    File f = fs->open(fn, FILE_READ);
    server.streamFile(f, ct); f.close();
  });
  server.on("/api/fs_op", HTTP_GET, []() {
    String op = server.arg("op"), drv = server.arg("drv"), p = server.arg("p");
    if (!p.startsWith("/")) p = "/" + p;
    fs::FS *fs = getDiskFs(drv);
    if (fs) {
      if (op == "mkdir") fs->mkdir(p);
      else if (op == "ren") { String d = server.arg("dst"); if (!d.startsWith("/")) d = "/" + d; fs->rename(p, d); }
      else if (op == "del") { File f = fs->open(p); bool isD = f && f.isDirectory(); if (f) f.close(); if (isD) fs->rmdir(p); else fs->remove(p); }
      else if (op == "cp" || op == "mv") {
        String dDrv = server.hasArg("ddrv") ? server.arg("ddrv") : drv;
        String d = server.arg("dst"); if (!d.startsWith("/")) d = "/" + d;
        copyFileCrossDisk(drv, p, dDrv, d, op == "mv");
      }
    }
    server.send(200, "text/plain", "OK");
  });
  static File fsUpFile;
  server.on("/api/fs_upload", HTTP_POST, []() { server.send(200, "text/plain", "OK"); }, []() {
    HTTPUpload& up = server.upload();
    String drv = server.hasArg("drv") ? server.arg("drv") : "lfs";
    String dir = server.hasArg("dir") ? server.arg("dir") : "/";
    if (!dir.startsWith("/")) dir = "/" + dir;
    fs::FS *fs = getDiskFs(drv);
    if (!fs) return;
    if (up.status == UPLOAD_FILE_START) {
      String fn = (dir == "/" ? "" : dir) + "/" + up.filename;
      fsUpFile = fs->open(fn, FILE_WRITE);
    } else if (up.status == UPLOAD_FILE_WRITE && fsUpFile) {
      fsUpFile.write(up.buf, up.currentSize);
    } else if (up.status == UPLOAD_FILE_END && fsUpFile) {
      fsUpFile.close();
    }
  });
  server.on("/api/node_cfg", HTTP_GET, []() {
    String id = server.arg("id");
    for (auto &n : state.loraNodes) {
      if (n.id == id) {
        if (server.hasArg("alias")) { n.aliasName = server.arg("alias"); prefs.begin("mesh_ai_hub", false); prefs.putString(("al_" + id).c_str(), n.aliasName); prefs.end(); }
        if (server.hasArg("zn")) { n.zoneTag = server.arg("zn").toInt(); prefs.begin("mesh_ai_hub", false); prefs.putUChar(("zn_" + id).c_str(), n.zoneTag); prefs.end(); }
        if (server.hasArg("br")) { n.bridgeMode = server.arg("br").toInt(); prefs.begin("mesh_ai_hub", false); prefs.putUChar(("br_" + id).c_str(), n.bridgeMode); prefs.end(); }
      }
    }
    server.send(200, "text/plain", "OK");
  });

  server.begin();
}
void handleWebServer() { server.handleClient(); }
#endif

