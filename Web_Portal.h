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
        <input type="number" step="0.0001" id="fixedLat" placeholder="Широта">
        <input type="number" step="0.0001" id="fixedLon" placeholder="Долгота">
        <input type="number" step="1" id="fixedAlt" placeholder="Высота, м" style="width:95px;">
     </div>
      <button class="sec" type="button" onclick="getPhoneGeo()">Взять координаты из телефона</button>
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
      <thead><tr><th>Слайд</th><th>В LoRa</th><th>Имя (Alias)</th><th>ID / MAC</th><th>Канал</th><th>Показания</th><th>RSSI / С/Ш</th><th>Был</th><th>Инфо</th></tr></thead>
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
      <label>Яркость OLED (0..255)</label>
      <input type="range" min="1" max="255" id="internalOledBrightness" oninput="setBrightLive()">
      <label>Яркость LED: Норма (%) / При ошибке (%)</label>
      <div style="display:flex;gap:4px;">
        <input type="number" min="5" max="100" id="ledNormPct" title="Норма (по умолч. 60%)">
        <input type="number" min="10" max="100" id="ledErrPct" title="Ошибка (по умолч. 88%)">
      </div>
      <label>Ночная яркость экранов и LED (%, с 23:00 до 06:00)</label>
      <input type="number" min="5" max="100" id="nightDimPct" placeholder="35">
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
        <label class="chk" style="margin:0;" title="Авто (А) = слайды меняются по таймеру; Ручной (Р) = переключение только кнопкой"><input type="checkbox" id="manualCarousel"> Ручной режим (Р)</label>
      </div>
      <label class="chk"><input type="checkbox" id="faceScreenEnabled"> Слайд 1: Живой маскот (сон 21-05)</label>
      <label class="chk"><input type="checkbox" id="statusScreenEnabled"> Слайд Джарвиса (рандом + диагн.)</label>
      <label class="chk"><input type="checkbox" id="clockScreenEnabled"> Слайд 2: Крупные часы + дата</label>
      <label class="chk"><input type="checkbox" id="ntpScreenEnabled"> Слайд 3: NTP-часы (GPS / NET)</label>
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
  <div class="grid">
    <div class="card">
      <h4>Расширители I2C и 8 каналов Реле</h4>
      <div style="display:flex;gap:10px;">
        <label class="chk" style="margin:0;"><input type="checkbox" id="pca9685Enabled"> PCA9685 (0x40, 100..115)</label>
        <label class="chk" style="margin:0;"><input type="checkbox" id="mcp23017Enabled"> MCP23017 (0x20, 200..215)</label>
      </div>
      <div id="relays_cfg_box" style="margin-top:6px;"></div>
    </div>
    <div class="card">
      <h4 title="0/255=выкл | 1..48=прямо к ESP32 | 100..115=модуль ШИМ PCA9685 | 200..215=MCP23017">12 индикаторов и RGB-бар ИИ <button type="button" class="warn" style="margin:0 0 0 6px;padding:3px 8px;" onclick="apiCmd('/api/led_test')">Тест всех диодов</button></h4>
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
    <h4>Память (SRAM / PSRAM / LittleFS / microSD) <button type="button" class="ok" style="margin:0 0 0 8px;padding:3px 9px;" onclick="loadFsList()">Обновить</button></h4>
    <div id="fs_stats" style="font-size:12px;color:#38bdf8;margin-bottom:8px;">Загрузка...</div>
    <table>
      <thead><tr><th>Файл</th><th>Размер (Б)</th><th>Действия</th></tr></thead>
      <tbody id="fs_tbl"></tbody>
    </table>
    <pre id="fs_view" style="display:none;max-height:180px;overflow:auto;background:#0f172a;border:1px solid #334155;padding:8px;border-radius:5px;font-size:11px;margin-top:8px;"></pre>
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
      <label class="chk"><input type="checkbox" id="aiGatewayEnabled"> Включить связь с ПК</label>
      <label class="chk"><input type="checkbox" id="forwardLoraToVoice"> Озвучивать входящие LoRa на ПК</label>
      <label>IP компьютера / Имя ИИ (%AIname%)</label>
      <div style="display:flex;gap:4px;"><input type="text" id="pcHostIp"><input type="text" id="aiName" maxlength="16"></div>
      <label>Порты (KoboldCpp / Голосовой мост)</label>
      <div style="display:flex;gap:4px;"><input type="number" id="koboldPort"><input type="number" id="bridgePort"></div>
      <label>Реле 1 (Пин / Имя) и Реле 2 (Пин / Имя)</label>
      <div style="display:flex;gap:4px;"><input type="number" id="relay1Pin" style="width:55px;"><input type="text" id="relay1Name"><input type="number" id="relay2Pin" style="width:55px;"><input type="text" id="relay2Name"></div>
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
      <label class="chk"><input type="checkbox" id="guestPortalEnabled"> Гостевой доступ (AP + Captive Portal)</label>
      <div style="display:grid;grid-template-columns:1.2fr 1fr 65px;gap:4px;margin-top:4px;">
        <input type="text" id="apSsid" placeholder="Meshtastic-ZLA" title="Имя гостевой сети латиницей (например: Meshtastic-Mashzavod или Meshtastic-Gagarina)">
        <input type="password" id="adminKey" placeholder="Кодовая фраза" title="Секретная фраза для разблокировки админки по LoRa (например: сим сим откройся)">
        <input type="number" id="adminRssiMin" placeholder="-55" title="Минимальный RSSI в дБм для открытия админки рядом со шлюзом">
      </div>
      <label>SSID / Пароль Wi-Fi / Пул NTP / Часовой пояс (сек)</label>
      <div style="display:flex;gap:4px;"><input type="text" id="wifiSsid"><input type="password" id="wifiPass"></div>
      <div style="display:flex;gap:4px;margin-top:4px;"><input type="text" id="ntpPool"><input type="number" id="gmtOffsetSec" style="width:90px;"></div>
      <div style="display:flex;gap:8px;"><label class="chk"><input type="checkbox" id="ntpServerEnabled"> NTP-сервер</label><label class="chk"><input type="checkbox" id="imperialUnits"> °F/inHg</label></div>
    </div>
  </div>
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
    <div style="display:flex;gap:4px;margin-bottom:8px;">
      <input type="text" id="ni_alias" maxlength="32" placeholder="Отображаемое имя (Alias)">
      <button class="ok" style="margin:0;" onclick="saveNodeAlias()">Сохранить имя</button>
    </div>
    <div style="font-size:12px;color:#94a3b8;margin-bottom:4px;">Запросы в эфир (want_response):</div>
    <div style="display:flex;flex-wrap:wrap;gap:4px;">
      <button class="sec" style="margin:0;padding:4px 8px;" onclick="qNode(1)">Профиль</button>
      <button class="sec" style="margin:0;padding:4px 8px;" onclick="qNode(2)">Геолокация</button>
      <button class="sec" style="margin:0;padding:4px 8px;" onclick="qNode(3)">Маршрут</button>
      <button class="sec" style="margin:0;padding:4px 8px;" onclick="qNode(4)">Окружение</button>
      <button class="sec" style="margin:0;padding:4px 8px;" onclick="qNode(5)">Питание</button>
    </div>
    <button class="warn" style="margin-top:10px;width:100%;" onclick="document.getElementById('nodeInfoModal').style.display='none'">Закрыть</button>
  </div>
</div>
<div id="geoMapModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.9);z-index:1004;align-items:center;justify-content:center;padding:12px;">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:820px;padding:12px;">
    <div style="display:flex;flex-wrap:wrap;gap:6px;justify-content:space-between;align-items:center;margin-bottom:8px;">
      <b style="color:#38bdf8;">Карта нод Meshtastic</b>
      <div style="display:flex;gap:4px;">
        <select id="map_prov" style="width:130px;margin:0;" onchange="renderGeoMap()"><option value="osm">OpenStreetMap</option><option value="google">Google</option><option value="yandex">Яндекс</option><option value="topo">OpenTopoMap</option></select>
        <select id="map_layer" style="width:125px;margin:0;" onchange="renderGeoMap()"><option value="m">Схема</option><option value="s">Спутник</option><option value="y">Гибрид</option><option value="p">Карта высот</option></select>
        <button class="warn" style="margin:0;padding:5px 12px;" onclick="document.getElementById('geoMapModal').style.display='none'">Закрыть</button>
      </div>
    </div>
    <div id="geo_map_box" style="width:100%;height:380px;background:#0f172a;border:1px solid #334155;border-radius:6px;"></div>
  </div>
</div>
<div id="radarModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.9);z-index:1005;align-items:center;justify-content:center;padding:12px;">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:680px;padding:12px;">
    <div style="display:flex;flex-wrap:wrap;gap:6px;justify-content:space-between;align-items:center;margin-bottom:8px;">
      <b style="color:#38bdf8;">Радар поиска: <span id="rad_info" style="color:#4ade80;">выберите маяк</span></b>
      <div style="display:flex;gap:4px;">
        <select id="rad_scale" style="width:95px;margin:0;" onchange="renderRadar()"><option value="100">100 м</option><option value="500">500 м</option><option value="1000" selected>1 км</option><option value="5000">5 км</option><option value="15000">15 км</option></select>
        <select id="rad_flt" style="width:105px;margin:0;" onchange="renderRadar()"><option value="all">Все каналы</option><option value="LoRa">Только LoRa</option><option value="MQTT">MQTT</option></select>
        <button class="warn" style="margin:0;padding:5px 12px;" onclick="document.getElementById('radarModal').style.display='none'">Закрыть</button>
      </div>
    </div>
    <div id="radar_box" style="width:100%;height:360px;background:#0f172a;border:1px solid #334155;border-radius:6px;"></div>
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
  'i2sBclkPin','i2sLrcPin','i2sDinPin','audioVolPct','sdCsPin'
];
window.helpDb = {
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
function loadCfg(){fetch('/api/config').then(r=>r.json()).then(d=>{fields.forEach(k=>{const el=document.getElementById(k);if(el&&d[k]!==undefined){if(el.type==='checkbox')el.checked=!!d[k];else el.value=d[k];}});const m=(d.alarmDaysMask!==undefined)?d.alarmDaysMask:127;for(let i=0;i<7;i++){const cb=document.getElementById('ad'+i);if(cb)cb.checked=!!(m&(1<<i));}});}
function saveAll(){const p=new URLSearchParams();fields.forEach(k=>{const el=document.getElementById(k);if(el)p.append(k,el.type==='checkbox'?(el.checked?'1':'0'):el.value);});let m=0;for(let i=0;i<7;i++){const cb=document.getElementById('ad'+i);if(cb&&cb.checked)m|=(1<<i);}p.append('alarmDaysMask',m);fetch('/api/save',{method:'POST',body:p}).then(()=>alert('Сохранено! Перезагрузка...'));}
function setBrightLive(){fetch('/api/brightness?int='+document.getElementById('internalOledBrightness').value+'&ext='+document.getElementById('extDispBrightness').value);}
function apiCmd(u){fetch(u).then(()=>refreshState());}
function getPhoneGeo(){navigator.geolocation.getCurrentPosition(p=>{document.getElementById('fixedLat').value=p.coords.latitude.toFixed(5);document.getElementById('fixedLon').value=p.coords.longitude.toFixed(5);document.getElementById('coordSource').value='2';});}
function sendChat(m){const i=document.getElementById('chat_in'),t=i.value.trim();if(!t)return;i.value='';fetch('/api/chat?mode='+m+'&to='+encodeURIComponent(document.getElementById('chat_to').value)+'&msg='+encodeURIComponent(t)).then(()=>refreshState());}
function toggleNode(id,c){fetch('/api/node_sel?id='+encodeURIComponent(id)+'&sel='+(c?'1':'0'));}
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
    const sortedNodes=(s.nodes||[]).slice().sort((a,b)=>(a.ago||0)-(b.ago||0));
    window.lastNodes=sortedNodes;
    document.getElementById('nodes_tbl').innerHTML=sortedNodes.map(n=>`<tr><td><input type="checkbox" ${n.sel?'checked':''} onchange="toggleNode('${n.id}',this.checked)"></td><td><input type="checkbox" ${n.rel?'checked':''} onchange="toggleRelayLora('${n.id}',this.checked)"></td><td><b>${esc(n.alias||n.name)}</b>${n.pki?' 🔒':''}</td><td>${esc(n.id)}</td><td>${esc(n.via)}</td><td>${esc(n.th)}</td><td>${n.rssi||'-'} / ${fmtSnr(n.snr)}</td><td>${fmtAgo(n.ago||0)}</td><td><button class="sec" style="margin:0;padding:2px 7px;" onclick="openNodeInfo('${n.id}')">Инфо</button></td></tr>`).join('');
    document.getElementById('home_nodes_tbl').innerHTML=sortedNodes.map(n=>`<tr><td>${esc(n.lname)}</td><td><b>${esc(n.name)}</b>${n.pki?' 🔒':''}</td><td>${esc(n.id)}</td><td>${esc(n.via)}</td><td>${n.rssi||'-'}</td><td>${fmtSnr(n.snr)}</td><td>${fmtAgo(n.ago||0)}</td></tr>`).join('');
    document.getElementById('chat_box').innerHTML=s.chat.map(m=>`<div class="msg"><b>[${esc(m.t)}] ${esc(m.s)}:</b> ${esc(m.txt)}</div>`).join('');
    const rxArr=(s.rxLog||[]).slice().reverse(), txArr=(s.txLog||[]).slice().reverse();
    document.getElementById('rx_log_box').innerHTML=rxArr.length?rxArr.map(x=>`<div>${esc(x)}</div>`).join(''):'<div style="color:#64748b;">Жду данных...</div>';
    document.getElementById('tx_log_box').innerHTML=txArr.length?txArr.map(x=>`<div>${esc(x)}</div>`).join(''):'<div style="color:#64748b;">Жду данных...</div>';
    const sel=document.getElementById('chat_to'),cv=sel.value;
    sel.innerHTML='<option value="broadcast">Общий канал</option>'+s.nodes.map(n=>`<option value="${n.id}">ЛС: ${n.name}</option>`).join('');
    if([...sel.options].some(o=>o.value===cv))sel.value=cv;
  });
}
function toggleRelayLora(id,c){fetch('/api/node_cfg?id='+encodeURIComponent(id)+'&rel='+(c?'1':'0'));}
function openNodeInfo(id){
  const n=(window.lastNodes||[]).find(x=>x.id===id);if(!n)return;
  window.curInfoId=id;document.getElementById('ni_title').innerText=(n.alias||n.name)+' ('+n.id+')';
  document.getElementById('ni_alias').value=n.alias||'';
  document.getElementById('ni_body').innerHTML=`Имя в эфире: <b>${n.lname}</b> (${n.name})<br>Канал: <b>${n.via}</b> | RSSI: <b>${n.rssi}</b> | SNR: <b>${n.snr}</b><br>Телеметрия: <b>${n.th}</b> | АКБ: <b>${n.bat>=0?n.bat+'%':'--'}</b><br>Координаты: <b>${n.lat||0}, ${n.lon||0}</b>`;
  document.getElementById('nodeInfoModal').style.display='flex';
}
function saveNodeAlias(){fetch('/api/node_cfg?id='+encodeURIComponent(window.curInfoId)+'&alias='+encodeURIComponent(document.getElementById('ni_alias').value)).then(()=>refreshState());}
function qNode(q){fetch('/api/node_query?id='+encodeURIComponent(window.curInfoId)+'&q='+q);}
function setUiLang(v){fetch('/api/lang?v='+v).then(()=>location.reload());}
function syncTimeSrc(src){
  let u='/api/time_sync?src='+src;
  if(src===4)u+='&utc='+Math.floor(Date.now()/1000);
  fetch(u).then(()=>refreshState());
}
function openGeoMap(){
  document.getElementById('geoMapModal').style.display='flex';
  if(!window.L){
    const u='https:/'+'/https://unpkg.com';
    const c=document.createElement('link');c.rel='stylesheet';c.href=u+'.css';document.head.appendChild(c);
    const s=document.createElement('script');s.src=u+'.js';s.onload=renderGeoMap;document.head.appendChild(s);
  }else renderGeoMap();
}
function renderGeoMap(){
  if(!window.L)return;const box=document.getElementById('geo_map_box');
  if(window.lMap)window.lMap.remove();
  const bLat=parseFloat(document.getElementById('fixedLat').value)||55.1711,bLon=parseFloat(document.getElementById('fixedLon').value)||59.6508;
  window.lMap=L.map(box).setView([bLat,bLon],13);
  const p=document.getElementById('map_prov').value,ly=document.getElementById('map_layer').value;
  const pr='https:/'+'/';
  let url=pr+'{s}.tile.openstreetmap.org/{z}/{x}/{y}.png';
  if(p==='google')url=pr+`https://google.com{ly}&x={x}&y={y}&z={z}`;
  else if(p==='yandex')url=pr+`core-renderer-tiles.maps.yandex.net/tiles?l=${ly==='s'?'sat':'map'}&x={x}&y={y}&z={z}&scale=1&lang=ru_RU`;
  else if(p==='topo')url=pr+'{s}.tile.opentopomap.org/{z}/{x}/{y}.png';
  L.tileLayer(url,{maxZoom:18}).addTo(window.lMap);
  L.marker([bLat,bLon]).addTo(window.lMap).bindPopup('<b>БАЗА (Я)</b>');
  (window.lastNodes||[]).filter(n=>n.lat&&n.lon).forEach(n=>{
    L.marker([n.lat,n.lon]).addTo(window.lMap).bindPopup(`<b>${n.alias||n.name}</b> (${n.id})<br>RSSI: ${n.rssi} | SNR: ${n.snr}`);
    L.polyline([[bLat,bLon],[n.lat,n.lon]],{color:'#38bdf8',weight:1.5,dashArray:'4,4'}).addTo(window.lMap);
  });
}
function loadFsList(){
  fetch('/api/fs_list').then(r=>r.json()).then(d=>{
    document.getElementById('fs_stats').innerText=`SRAM: ${(d.sram/1024).toFixed(1)} КБ | PSRAM: ${(d.psram/1024).toFixed(1)} КБ | LittleFS: ${d.lfsUsed}/${d.lfsTot} Б | SD: ${d.sdOk?(d.sdUsed+'/'+d.sdTot+' КБ'):'нет'}`;
    document.getElementById('fs_tbl').innerHTML=(d.files||[]).map(f=>`<tr><td>${f.n}</td><td>${f.s}</td><td><button class="sec" style="margin:0;padding:2px 7px;" onclick="viewFs('${f.n}')">Просмотр</button> <a href="/api/fs_get?f=${encodeURIComponent(f.n)}" download="${f.n}" style="color:#38bdf8;margin:0 4px;">Скачать</a> <button class="warn" style="margin:0;padding:2px 7px;" onclick="delFs('${f.n}')">Удалить</button></td></tr>`).join('')||'<tr><td colspan="3">Файлов нет</td></tr>';
  });
}
function viewFs(n){fetch('/api/fs_get?f='+encodeURIComponent(n)).then(r=>r.text()).then(t=>{const v=document.getElementById('fs_view');v.style.display='block';v.innerText=t;});}
function delFs(n){if(confirm('Удалить '+n+'?'))fetch('/api/fs_del?f='+encodeURIComponent(n)).then(()=>loadFsList());}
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
loadCfg();refreshState();setInterval(refreshState,2500);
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
    j += "\"gpsEnabled\":" + String(cfg.gpsEnabled ? 1 : 0) + ",\"gpsPwrPin\":" + String(cfg.gpsPwrPin) + ",\"gpsRxPin\":" + String(cfg.gpsRxPin) + ",\"gpsTxPin\":" + String(cfg.gpsTxPin) + ",\"coordSource\":" + String(cfg.coordSource) + ",\"fixedLat\":" + String(cfg.fixedLat, 5) + ",\"fixedLon\":" + String(cfg.fixedLon, 5) + ",\"fixedAlt\":" + String((int)cfg.fixedAlt) + ",";
    j += "\"sensorBaroModel\":" + String(cfg.sensorBaroModel) + ",\"sensorHumModel\":" + String(cfg.sensorHumModel) + ",\"sensorLightModel\":" + String(cfg.sensorLightModel) + ",\"sensorLightPin\":" + String(cfg.sensorLightPin) + ",\"sensorWindModel\":" + String(cfg.sensorWindModel) + ",\"sensorWindPin\":" + String(cfg.sensorWindPin) + ",\"sensorLiqModel\":" + String(cfg.sensorLiqModel) + ",\"sensorLiqPin1\":" + String(cfg.sensorLiqPin1) + ",\"sensorLiqPin2\":" + String(cfg.sensorLiqPin2) + ",\"tankEmptyCm\":" + String(cfg.tankEmptyCm) + ",\"sensorDs18Pin\":" + String(cfg.sensorDs18Pin) + ",\"tempOffset\":" + String(cfg.tempOffset, 1) + ",\"sensorSdaPin\":" + String(cfg.sensorSdaPin) + ",\"sensorSclPin\":" + String(cfg.sensorSclPin) + ",";
    j += "\"loraEnabled\":" + String(cfg.loraEnabled ? 1 : 0) + ",\"loraTxEnabled\":" + String(cfg.loraTxEnabled ? 1 : 0) + ",\"loraUseLdo\":" + String(cfg.loraUseLdo ? 1 : 0) + ",\"loraFreq\":" + String(cfg.loraFreq, 3) + ",\"loraFreqOffset\":" + String(cfg.loraFreqOffset, 1) + ",\"loraChanNum\":" + String(cfg.loraChanNum) + ",\"loraCustomModem\":" + String(cfg.loraCustomModem ? 1 : 0) + ",\"loraModemPreset\":" + String(cfg.loraModemPreset) + ",\"loraBw\":" + String((int)cfg.loraBw) + ",\"loraSf\":" + String(cfg.loraSf) + ",\"loraCr\":" + String(cfg.loraCr) + ",\"loraRole\":" + String(cfg.loraRole) + ",\"loraRebroadcast\":" + String(cfg.loraRebroadcast) + ",\"loraHopLimit\":" + String(cfg.loraHopLimit) + ",\"loraBeaconSec\":" + String(cfg.loraBeaconSec) + ",\"loraPosSec\":" + String(cfg.loraPosSec) + ",\"loraUnlicensed\":" + String(cfg.loraUnlicensed ? 1 : 0) + ",\"loraOkToMqtt\":" + String(cfg.loraOkToMqtt ? 1 : 0) + ",\"loraChanUplink\":" + String(cfg.loraChanUplink ? 1 : 0) + ",\"loraChanDownlink\":" + String(cfg.loraChanDownlink ? 1 : 0) + ",\"loraTxPower\":" + String(cfg.loraTxPower) + ",\"loraTcxo\":" + String(cfg.loraTcxo) + ",\"loraRxBoost\":" + String(cfg.loraRxBoost) + ",\"loraLdro\":" + String(cfg.loraLdro) + ",";
    j += "\"loraCsPin\":" + String(cfg.loraCsPin) + ",\"loraDio1Pin\":" + String(cfg.loraDio1Pin) + ",\"loraRstPin\":" + String(cfg.loraRstPin) + ",\"loraBusyPin\":" + String(cfg.loraBusyPin) + ",\"loraSckPin\":" + String(cfg.loraSckPin) + ",\"loraMisoPin\":" + String(cfg.loraMisoPin) + ",\"loraMosiPin\":" + String(cfg.loraMosiPin) + ",\"loraFemPwrPin\":" + String(cfg.loraFemPwrPin) + ",\"loraFemCsdPin\":" + String(cfg.loraFemCsdPin) + ",\"loraFemRxPin\":" + String(cfg.loraFemRxPin) + ",\"loraFemTxPin\":" + String(cfg.loraFemTxPin) + ",\"loraVextPin\":" + String(cfg.loraVextPin) + ",\"nodeShortName\":\"" + jsonEsc(cfg.nodeShortName) + "\",\"nodeLongName\":\"" + jsonEsc(cfg.nodeLongName) + "\",\"loraChanName\":\"" + jsonEsc(cfg.loraChanName) + "\",\"loraChanPsk\":\"" + jsonEsc(cfg.loraChanPsk) + "\",\"loraPrivKey\":\"" + jsonEsc(cfg.loraPrivKey) + "\",\"loraPubKey\":\"" + jsonEsc(cfg.loraPubKey) + "\",\"loraAllowLegacyDm\":" + String(cfg.loraAllowLegacyDm ? 1 : 0) + ",";
    j += "\"mqttEnabled\":" + String(cfg.mqttEnabled ? 1 : 0) + ",\"mqttServer\":\"" + jsonEsc(cfg.mqttServer) + "\",\"mqttPort\":" + String(cfg.mqttPort) + ",\"mqttUser\":\"" + jsonEsc(cfg.mqttUser) + "\",\"mqttPass\":\"" + jsonEsc(cfg.mqttPass) + "\",\"mqttTopic\":\"" + jsonEsc(cfg.mqttTopic) + "\",\"mqttBridgeLora\":" + String(cfg.mqttBridgeLora ? 1 : 0) + ",";
    j += "\"internalOledEnabled\":" + String(cfg.internalOledEnabled ? 1 : 0) + ",\"internalOledMirror\":" + String(cfg.internalOledMirror ? 1 : 0) + ",\"internalOledBrightness\":" + String(cfg.internalOledBrightness) + ",\"nightDimPct\":" + String(cfg.nightDimPct) + ",\"extDispBus\":" + String(cfg.extDispBus) + ",\"extDispChip\":" + String(cfg.extDispChip) + ",\"extDispW\":" + String(cfg.extDispW) + ",\"extDispH\":" + String(cfg.extDispH) + ",\"extDispBrightness\":" + String(cfg.extDispBrightness) + ",\"extDispSdaMosi\":" + String(cfg.extDispSdaMosi) + ",\"extDispSclSclk\":" + String(cfg.extDispSclSclk) + ",\"extDispCs\":" + String(cfg.extDispCs) + ",\"extDispDc\":" + String(cfg.extDispDc) + ",\"extDispRst\":" + String(cfg.extDispRst) + ",\"extDispBl\":" + String(cfg.extDispBl) + ",";
    j += "\"btnPin\":" + String(cfg.btnPin) + ",\"launcherBtnPin\":" + String(cfg.launcherBtnPin) + ",\"launcherScreenEnabled\":" + String(cfg.launcherScreenEnabled ? 1 : 0) + ",\"touchType\":" + String(cfg.touchType) + ",\"touchPin1\":" + String(cfg.touchPin1) + ",\"touchPin2\":" + String(cfg.touchPin2) + ",\"touchPin3\":" + String(cfg.touchPin3) + ",\"touchPin4\":" + String(cfg.touchPin4) + ",\"touchRot\":" + String(cfg.touchRot) + ",\"carouselSec\":" + String(cfg.carouselSec) + ",\"faceScreenEnabled\":" + String(cfg.faceScreenEnabled ? 1 : 0) + ",\"statusScreenEnabled\":" + String(cfg.statusScreenEnabled ? 1 : 0) + ",\"clockScreenEnabled\":" + String(cfg.clockScreenEnabled ? 1 : 0) + ",\"ntpScreenEnabled\":" + String(cfg.ntpScreenEnabled ? 1 : 0) + ",\"chatScreenEnabled\":" + String(cfg.chatScreenEnabled ? 1 : 0) + ",\"calScreenEnabled\":" + String(cfg.calScreenEnabled ? 1 : 0) + ",";
    j += "\"ledLoraPin\":" + String(cfg.ledLoraPin) + ",\"ledTimerPin\":" + String(cfg.ledTimerPin) + ",\"ledTempPin\":" + String(cfg.ledTempPin) + ",\"ledAlarmPin\":" + String(cfg.ledAlarmPin) + ",\"ledNet24Pin\":" + String(cfg.ledNet24Pin) + ",\"ledGpsPin\":" + String(cfg.ledGpsPin) + ",\"ledMqttPin\":" + String(cfg.ledMqttPin) + ",\"rgbMode\":" + String(cfg.rgbMode) + ",\"rgbRPin\":" + String(cfg.rgbRPin) + ",\"rgbGPin\":" + String(cfg.rgbGPin) + ",\"rgbBPin\":" + String(cfg.rgbBPin) + ",";
    j += "\"usbDetectPin\":" + String(cfg.usbDetectPin) + ",\"solarAdcPin\":" + String(cfg.solarAdcPin) + ",\"solarMaxV\":" + String(cfg.solarMaxV, 1) + ",\"batAdcPin\":" + String(cfg.batAdcPin) + ",\"batDivMult\":" + String(cfg.batDivMult, 2) + ",\"ledNormPct\":" + String(cfg.ledNormPct) + ",\"ledErrPct\":" + String(cfg.ledErrPct) + "}";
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
    String j = "{\"gpsTime\":\"" + formatTimeHMS(gpsLoc) + "\",\"netTime\":\"" + formatTimeHMS(netLoc) + "\",\"loraTime\":\"" + formatTimeHMS(loraLoc) + "\",\"espTime\":\"" + formatTimeHMS(espLoc) + "\",\"tAuto\":" + String(state.timeSrcAuto) + ",\"tMan\":" + String(state.timeSrcManual) + ",\"aiOn\":" + String(aiAlive ? 1 : 0) + ",\"sats\":" + String(state.gpsSats) + ",\"acc\":\"" + fmtDist(state.accuracyMeters) + "\",\"pwrStr\":\"" + jsonEsc(pwrStr) + "\",\"taStr\":\"" + jsonEsc(taStr) + "\",\"homeStr\":\"" + jsonEsc(homeStr) + "\",\"netStr\":\"" + jsonEsc(netStr) + "\",\"wCode\":" + String(state.netWeatherCode) + ",\"wSpd\":" + wSpdStr + ",\"wDir\":" + String(state.netWindDir) + ",\"ip\":\"" + state.ipAddress + "\",\"mqtt\":" + String(state.mqttConnected ? 1 : 0) + ",\"r1\":" + String(state.relay1State ? 1 : 0) + ",\"r2\":" + String(state.relay2State ? 1 : 0) + ",\"lrx\":" + String(state.loraRxCount) + ",\"ltx\":" + String(state.loraTxCount) + ",\"ldbg\":\"" + jsonEsc(state.loraDebug) + "\",\"chat\":[";
    for (size_t i = 0; i < state.chatHistory.size(); i++) { if (i > 0) j += ","; const auto &m = state.chatHistory.at(i); j += "{\"t\":\"" + m.timeStr + "\",\"s\":\"" + jsonEsc(m.sender) + "\",\"txt\":\"" + jsonEsc(m.text) + "\"}"; }
    j += "],\"nodes\":[";
      for (size_t i = 0; i < state.loraNodes.size(); i++) { if (i > 0) j += ","; const auto &n = state.loraNodes.at(i); String th = fmtTemp(n.temp) + " / " + (isnan(n.hum) ? "--" : String(n.hum, 0) + "%"); unsigned long agoSec = (millis() >= n.lastSeen) ? ((millis() - n.lastSeen) / 1000UL) : 0; j += "{\"id\":\"" + jsonEsc(n.id) + "\",\"name\":\"" + jsonEsc(n.shortName) + "\",\"lname\":\"" + jsonEsc(n.longName.length() > 0 ? n.longName : n.shortName) + "\",\"alias\":\"" + jsonEsc(n.aliasName) + "\",\"via\":\"" + n.via + "\",\"th\":\"" + jsonEsc(th) + "\",\"rssi\":" + String(n.rssi) + ",\"snr\":" + String(n.snr, 1) + ",\"bat\":" + String(n.batPct) + ",\"lat\":" + String(n.lat, 5) + ",\"lon\":" + String(n.lon, 5) + ",\"pki\":" + String(n.hasPubKey ? 1 : 0) + ",\"ago\":" + String(agoSec) + ",\"sel\":" + String(n.selectedForScreen ? 1 : 0) + ",\"rel\":" + String(n.relayToLora ? 1 : 0) + "}"; }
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
    saveConfig(); server.send(200, "text/plain", "OK"); delay(300); ESP.restart();
  });
  server.on("/api/brightness", HTTP_GET, []() { if (server.hasArg("int")) cfg.internalOledBrightness = server.arg("int").toInt(); if (server.hasArg("ext")) cfg.extDispBrightness = server.arg("ext").toInt(); state.brightnessDirty = true; server.send(200, "text/plain", "OK"); });
  server.on("/api/scan_nodes", HTTP_GET, []() { triggerNodeScan(); server.send(200, "text/plain", "OK"); });
  server.on("/api/next_slide", HTTP_GET, []() { state.nextSlideRequested = true; server.send(200, "text/plain", "OK"); });
  server.on("/api/wake_ai", HTTP_GET, []() { triggerJarvisWake(); server.send(200, "text/plain", "OK"); });
  server.on("/api/relay", HTTP_GET, []() { int id = server.arg("id").toInt(); if (id == 1) setRelayState(1, !state.relay1State); else if (id == 2) setRelayState(2, !state.relay2State); server.send(200, "text/plain", "OK"); });
  server.on("/api/timer", HTTP_GET, []() { uint32_t sec = server.arg("sec").toInt(); if (sec > 0) startTimerSec(sec); else stopTimer(); server.send(200, "text/plain", "OK"); });
   server.on("/api/node_sel", HTTP_GET, []() {
    String id = server.arg("id");
    bool sel = (server.arg("sel") == "1");
    for (auto &n : state.loraNodes) {
      if (n.id == id) n.selectedForScreen = sel;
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
  server.on("/api/fs_list", HTTP_GET, []() { server.send(200, "application/json", getStorageStatsJson()); });
  server.on("/api/fs_get", HTTP_GET, []() {
    String fn = server.arg("f"); if (!fn.startsWith("/")) fn = "/" + fn;
    fs::FS &fsRef = sdReady ? (fs::FS &)SD : (fs::FS &)LittleFS;
    if (!fsRef.exists(fn)) { server.send(404, "text/plain", "Not found"); return; }
    File f = fsRef.open(fn, FILE_READ);
    server.streamFile(f, "text/plain; charset=utf-8"); f.close();
  });
  server.on("/api/fs_del", HTTP_GET, []() {
    String fn = server.arg("f"); if (!fn.startsWith("/")) fn = "/" + fn;
    fs::FS &fsRef = sdReady ? (fs::FS &)SD : (fs::FS &)LittleFS;
    if (fsRef.exists(fn)) fsRef.remove(fn);
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/node_cfg", HTTP_GET, []() {
    String id = server.arg("id");
    for (auto &n : state.loraNodes) {
      if (n.id == id) {
        if (server.hasArg("alias")) { n.aliasName = server.arg("alias"); prefs.begin("mesh_ai_hub", false); prefs.putString(("al_" + id).c_str(), n.aliasName); prefs.end(); }
        if (server.hasArg("rel")) n.relayToLora = (server.arg("rel") == "1");
      }
    }
    server.send(200, "text/plain", "OK");
  });

  server.begin();
}
void handleWebServer() { server.handleClient(); }
#endif

