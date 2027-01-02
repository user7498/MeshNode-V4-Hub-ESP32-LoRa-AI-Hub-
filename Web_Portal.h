#ifndef WEB_PORTAL_H
#define WEB_PORTAL_H
#include <Arduino.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <DNSServer.h>
#include <lwip/etharp.h>
#include <lwip/ip_addr.h>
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
  .chat-box { height: 180px; overflow-y: auto; background: #0f172a; border: 1px solid #334155; padding: 8px 8px 26px 8px; border-radius: 5px; font-size: 13px; margin-bottom: 8px; scroll-padding-bottom: 26px; }
  @keyframes dmPulse { 0%,100%{opacity:1;} 50%{opacity:0.2;} }
  .dm-blink { animation: dmPulse 1s infinite; }
  .msg { margin-bottom: 5px; }
  .msg b { color: #38bdf8; }
  table { width: 100%; border-collapse: collapse; font-size: 12px; margin-top: 6px; }
  th, td { border-bottom: 1px solid #334155; padding: 6px 4px; text-align: left; }
  .stat-val { font-size: 18px; font-weight: 700; color: #f8fafc; }
</style>
</head>
<body>
<div style="display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:8px;margin-bottom:10px;">
  <h2 style="margin:0;display:flex;align-items:center;gap:6px;flex-wrap:wrap;">Mesh + NTP + AI Station <span id="chip_badge" style="background:#1e293b;border:1px solid #38bdf8;color:#7dd3fc;font-size:12px;padding:2px 7px;border-radius:5px;font-family:monospace;">[ESP32]</span></h2>
  <div style="display:flex;gap:6px;align-items:center;flex-wrap:wrap;">
    <button type="button" id="btn_apply_live" class="ok" style="margin:0;padding:7px 11px;" onclick="saveAll(true)" title="Применить все настройки сразу без перезагрузки платы">⚡ Применить</button>
    <button type="button" id="btn_save_reb" class="sec" style="margin:0;padding:7px 11px;" onclick="saveAll(false)" title="В целях удержания вас от ошибки и окирпичивания устройства не нажимайте физический RST во время записи!">💾 Сохранить и Ребут</button>
    <select id="uiLang" style="width:74px;margin:0;" onchange="setUiLang(this.value)">
      <option value="0">РУС</option>
      <option value="1">ENG</option>
    </select>
    <button class="sec" style="margin:0;padding:7px 10px;" onclick="showHelp('manual')" title="Полное руководство пользователя и экспорт настроек">?</button>
    <button class="sec" style="margin:0;padding:7px 11px;" onclick="toggleGear()" title="Пресеты плат, бэкап ZIP и выбор активных модулей">⚙️</button>
    <input type="file" id="cfg_imp_file" accept=".zip,.json" style="display:none;" onchange="handleCfgFile(this)">
  </div>
</div>
<div id="gear_box" style="display:none;background:#1e293b;border:1px solid #38bdf8;border-radius:8px;padding:10px;margin-bottom:10px;">
  <div style="display:flex;gap:8px;align-items:center;flex-wrap:wrap;padding-bottom:8px;margin-bottom:8px;border-bottom:1px solid #334155;">
    <span style="font-size:12px;color:#94a3b8;">Пресет платы:</span>
    <select id="hwPresetId" style="width:190px;margin:0;" onchange="applyPreset(this.value)">
      <option value="">Индивидуальный (ручной)</option>
      <option value="zero">Сброс в 0 (Чистый)</option>
      <option value="v43">Heltec V4.3 (Часы)</option>
      <option value="v42">Heltec V4.2 (GC1109)</option>
      <option value="v3">Heltec V3</option>
      <option value="c3">ESP32-C3 + E22</option>
      <option value="s3m">ESP32-S3 Mini + E22</option>
      <option value="cls">ESP32 Classic</option>
      <option value="clse">ESP32 Classic + E22</option>
    </select>
    <button type="button" class="sec" style="margin:0;padding:6px 10px;" onclick="exportCfgZip()" title="Скачать полный ZIP-архив настроек">📦 Экспорт ZIP</button>
    <button type="button" class="sec" style="margin:0;padding:6px 10px;" onclick="triggerCfgImport(-1)" title="Импорт настроек из ZIP или JSON">📂 Импорт ZIP/JSON</button>
  </div>
  <div style="display:grid;grid-template-columns:repeat(auto-fit,minmax(160px,1fr));gap:6px;">
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="1" onchange="syncMods(true)"> Радио LoRa</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="2" onchange="syncMods(true)"> Брокер MQTT</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="4" onchange="syncMods(true)"> Датчики и GPS</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="8" onchange="syncMods(true)"> Внешний экран / ТВ</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="16" onchange="syncMods(true)"> Реле и LED (I2C)</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="32" onchange="syncMods(true)"> ИИ-шлюз / Звук</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="64" onchange="syncMods(true)"> Гостевой AP и SD</label>
    <label class="chk" style="margin:0;"><input type="checkbox" class="mod-chk" data-bit="128" onchange="syncMods(true)"> Авто / БК</label>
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
      <h4>Погода (Внутренний / Внешний / Сеть)</h4>
      <div>Внутр.: <span class="stat-val" id="st_in">--</span></div>
      <div style="font-size:12px;color:#4ade80;margin-top:3px;line-height:1.35;" id="st_ext_sens">Внешн.: --</div>
      <div style="margin-top:4px;">Сеть: <span class="stat-val" id="st_out">--</span> <span id="st_out_ico" style="cursor:help;"></span> <span id="st_out_wnd" style="font-size:13px;color:#38bdf8;margin-left:4px;"></span></div>
      <div style="font-size:11.5px;color:#94a3b8;margin-top:4px;line-height:1.45;" id="st_net_row">IP: <b id="st_ip">0.0.0.0</b> | MQTT: <b id="st_mq">OFF</b> | <span onclick="document.getElementById('traf_modal').style.display='flex'" style="cursor:pointer;color:#38bdf8;text-decoration:underline;">LoRa RX/TX: <b id="st_lcnt">0/0</b></span></div>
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
  </div>
  <div style="display:grid; grid-template-columns: repeat(auto-fit, minmax(310px, 1fr)); gap:10px; margin-top:10px;">
    <div class="card" style="position:relative;">
      <h4 id="chat_hdr_bar">Чат ( <span id="ind_lora" style="color:#64748b;">●</span> LoRa / <span id="ind_mq1" style="color:#64748b;">●</span> MQTT / <span id="ind_ai" style="color:#64748b;">●</span> ИИ / <span id="ind_lan" style="color:#64748b;">●</span> Лок. )</h4>
      <div id="chat_sel_bar" style="display:none;background:#1e293b;border:1px solid #38bdf8;border-radius:5px;padding:4px 8px;margin-bottom:5px;font-size:12px;align-items:center;gap:6px;">
        <span>Выбрано: <b id="chat_sel_cnt">0</b></span>
        <button type="button" class="sec" style="margin:0 0 0 auto;padding:2px 7px;font-size:11px;" onclick="copySelectedChat()">📋 Копировать</button>
        <button type="button" class="warn" style="margin:0;padding:2px 7px;font-size:11px;" onclick="delSelectedChat()">🗑 Удалить</button>
        <button type="button" class="sec" style="margin:0;padding:2px 7px;font-size:11px;" onclick="exitChatSelectMode()">✕</button>
      </div>
      <div class="chat-box" id="chat_box"></div>
      <div id="chat_ctx_menu" style="display:none;position:fixed;background:#1e293b;border:1px solid #38bdf8;border-radius:8px;padding:6px;z-index:1100;box-shadow:0 8px 24px rgba(0,0,0,.65);min-width:195px;font-size:12.5px;"></div>
      <div style="display:flex;gap:5px;align-items:stretch;">
        <div id="chat_to_wrap" style="position:relative;display:flex;align-items:center;">
          <select id="chat_to" style="width:145px;margin:0;height:100%;" onchange="if(this.value!=='broadcast'&&window.unreadDmPeers)window.unreadDmPeers.delete(this.value);if(window.lastState)renderChatBox(window.lastState);">
            <option value="broadcast">Общий канал</option>
          </select>
          <span id="dm_new_badge" class="dm-blink" style="display:none;position:absolute;right:20px;pointer-events:none;font-size:14px;" title="Есть непрочитанные личные сообщения">📩</span>
        </div>
        <input type="text" id="chat_in" style="margin:0;" placeholder="Сообщение в эфир или вопрос ИИ..." oninput="updChatRemChars()">
        <button id="btn_send_air" style="margin:0;padding:3px 10px;line-height:1.15;min-width:76px;font-size:12px;" onclick="sendChat('lora')" title="Оставшиеся символы до лимита одного пакета LoRa (195 байт)"><div id="chat_rem_lbl" style="font-size:10.5px;font-weight:400;opacity:0.9;">97 симв.</div><div>В Эфир</div></button>
        <button id="btn_send_ai" class="ok" style="margin:0;padding:3px 8px;line-height:1.15;font-size:11.5px;" onclick="sendChat('ai')">Спросить<br>ИИ</button>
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
      <div style="display:flex;justify-content:space-between;align-items:center;border-bottom:1px solid #1e293b;padding-bottom:5px;margin-bottom:6px;gap:4px;flex-wrap:wrap;">
        <h4 style="margin:0;border:none;padding:0;">Пользователь и Устройство</h4>
        <div style="display:flex;gap:3px;flex-wrap:wrap;">
          <button type="button" id="btn_uband_1" class="tab active" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(1)">#1:869</button>
          <button type="button" id="btn_uband_2" class="tab" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(2)">#2:433</button>
          <button type="button" id="btn_uband_3" class="tab" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(3)">#3</button>
          <button type="button" id="btn_uband_4" class="tab" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(4)">#4</button>
          <button type="button" id="btn_uband_5" class="tab" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(5)">#5</button>
          <button type="button" id="btn_uband_6" class="tab" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(6)">#6</button>
        </div>
      </div>
      <label>Короткое имя (4 симв.) / Длинное имя (Общие)</label>
      <div style="display:flex;gap:4px;">
        <input type="text" maxlength="4" id="nodeShortName" style="width:85px;" placeholder="684c">
        <input type="text" maxlength="30" id="nodeLongName" placeholder="Meshtastic 684c">
      </div>
      <label class="chk"><input type="checkbox" id="loraUnlicensed"> Нелицензированный оператор (HAM)</label>
      <div id="user_band_1">
        <label>Роль устройства (Модуль #1)</label>
        <select id="loraRole">
          <option value="0">CLIENT (Клиент + ретрансляция)</option><option value="1">CLIENT_MUTE (Без ретрансляции)</option><option value="2">ROUTER (Маршрутизатор)</option><option value="3">ROUTER_LATE (Маршрутизатор досылки)</option><option value="4">REPEATER (Ретранслятор)</option><option value="5">TRACKER (Трекер)</option><option value="6">SENSOR (Метеодатчик)</option><option value="7">TAK (Тактическая карта ATAK)</option><option value="8">CLIENT_HIDDEN (Скрытый клиент)</option><option value="9">LOST_AND_FOUND (Маяк поиска)</option><option value="10">TAK_TRACKER (Трекер ATAK)</option><option value="11">ROUTER_CLIENT (Роутер + Клиент)</option>
        </select>
        <label>Режим ретрансляции (Модуль #1)</label>
        <select id="loraRebroadcast">
          <option value="0">ALL (Все пакеты сети)</option><option value="1">ALL_SKIP_DECODING (Без расшифровки)</option><option value="2">LOCAL_ONLY (Только свой канал)</option><option value="3">KNOWN_ONLY (Только известные ноды)</option>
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
        <label>Интервал NodeInfo (с) / Позиции (с) / Датчики (#1)</label>
        <div style="display:flex;gap:4px;">
          <input type="number" min="30" max="86400" id="loraBeaconSec">
          <input type="number" min="30" max="86400" id="loraPosSec">
          <select id="loraTelMin">
            <option value="0">Выкл</option><option value="15">15 мин</option><option value="30">30 мин</option><option value="60">1 час</option><option value="120">2 часа</option><option value="240">4 часа</option><option value="360">6 часов</option>
          </select>
        </div>
      </div>
      <div id="user_band_2" style="display:none;">
        <label>Роль устройства (Модуль #2)</label>
        <select id="lora2Role">
          <option value="0">CLIENT (Клиент + ретрансляция)</option><option value="1">CLIENT_MUTE (Без ретрансляции)</option><option value="2">ROUTER (Маршрутизатор)</option><option value="3">ROUTER_LATE (Маршрутизатор досылки)</option><option value="4">REPEATER (Ретранслятор)</option><option value="5">TRACKER (Трекер)</option><option value="6">SENSOR (Метеодатчик)</option><option value="7">TAK (Тактическая карта ATAK)</option><option value="8">CLIENT_HIDDEN (Скрытый клиент)</option><option value="9">LOST_AND_FOUND (Маяк поиска)</option><option value="10">TAK_TRACKER (Трекер ATAK)</option><option value="11">ROUTER_CLIENT (Роутер + Клиент)</option>
        </select>
        <label>Режим ретрансляции (Модуль #2)</label>
        <select id="lora2Rebroadcast">
          <option value="0">ALL (Все пакеты сети)</option><option value="1">ALL_SKIP_DECODING (Без расшифровки)</option><option value="2">LOCAL_ONLY (Только свой канал)</option><option value="3">KNOWN_ONLY (Только известные ноды)</option>
        </select>
        <label>Имя Канала #2 / Ключ PSK #2 (Base64)</label>
        <div style="display:flex;gap:4px;">
          <input type="text" id="lora2ChanName" placeholder="LongFast">
          <input type="text" id="lora2ChanPsk" placeholder="AQ==">
        </div>
        <div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:4px;">
          <label class="chk" style="margin:0;"><input type="checkbox" id="lora2ChanUplink"> Uplink MQTT</label>
          <label class="chk" style="margin:0;"><input type="checkbox" id="lora2ChanDownlink"> Downlink MQTT</label>
          <label class="chk" style="margin:0;"><input type="checkbox" id="lora2OkToMqtt"> OK to MQTT</label>
        </div>
        <label>Интервал NodeInfo (с) / Позиции (с) / Датчики (#2)</label>
        <div style="display:flex;gap:4px;">
          <input type="number" min="30" max="86400" id="lora2BeaconSec">
          <input type="number" min="30" max="86400" id="lora2PosSec">
          <select id="lora2TelMin">
            <option value="0">Выкл</option><option value="15">15 мин</option><option value="30">30 мин</option><option value="60">1 час</option><option value="120">2 часа</option><option value="240">4 часа</option><option value="360">6 часов</option>
          </select>
        </div>
      </div>
      <div id="user_band_ex_box"></div>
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
      <div style="display:flex;justify-content:space-between;align-items:center;border-bottom:1px solid #1e293b;padding-bottom:5px;margin-bottom:6px;gap:4px;flex-wrap:wrap;">
        <h4 style="margin:0;border:none;padding:0;">Радиомодули (6 шт.) <span class="qbtn" onclick="showHelp('lora')">?</span></h4>
        <div style="display:flex;gap:3px;flex-wrap:wrap;">
          <button type="button" id="btn_lband_1" class="tab active" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(1)">#1:869</button>
          <button type="button" id="btn_lband_2" class="tab" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(2)">#2:433</button>
          <button type="button" id="btn_lband_3" class="tab" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(3)">#3</button>
          <button type="button" id="btn_lband_4" class="tab" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(4)">#4</button>
          <button type="button" id="btn_lband_5" class="tab" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(5)">#5</button>
          <button type="button" id="btn_lband_6" class="tab" style="padding:3px 7px;font-size:11px;" onclick="switchLoraBandTab(6)">#6</button>
        </div>
      </div>
      <div id="lora_band_1">
        <div style="display:flex;gap:10px;flex-wrap:wrap;margin-top:4px;">
          <label class="chk" style="margin:0;"><input type="checkbox" id="loraTxEnabled"> Передача TX #1</label>
          <input type="checkbox" id="loraEnabled" style="display:none;">
        </div>
        <label>Чип модуля #1 / Частота (МГц) / Сдвиг (кГц)</label>
        <div style="display:grid;grid-template-columns:1.25fr 1fr 75px;gap:4px;">
          <select id="lora1ChipType" onchange="document.getElementById('loraEnabled').checked=(this.value!='0');"><option value="0">0 - Нет (Выкл)</option><option value="1">SX1262</option><option value="2">E22-400M</option><option value="3">SX1278</option></select>
          <input type="number" step="0.001" id="loraFreq" placeholder="869.075" oninput="updBandBtnLabels()">
          <input type="number" step="0.5" id="loraFreqOffset" placeholder="0.0">
        </div>
        <label>Слот канала (0 = прямая) / Hop Limit</label>
        <div style="display:flex;gap:4px;">
          <input type="number" min="0" max="104" id="loraChanNum">
          <input type="number" min="1" max="7" id="loraHopLimit">
        </div>
        <label>Пресет модема (Modem Preset)</label>
        <select id="loraModemPreset">
          <option value="0">LongFast (SF11 / BW250 / CR 4/5)</option>
          <option value="1">LongSlow (SF12 / BW125 / CR 4/8)</option>
          <option value="2">LongModerate (SF11 / BW125 / CR 4/8)</option>
          <option value="3">MediumFast (SF9 / BW250 / CR 4/5)</option>
          <option value="4">ShortFast (SF7 / BW250 / CR 4/5)</option>
          <option value="5">MediumSlow (SF10 / BW125 / CR 4/5)</option>
          <option value="6">ShortSlow (SF8 / BW250 / CR 4/5)</option>
          <option value="7">ShortTurbo (SF7 / BW500 / CR 4/5)</option>
        </select>
        <label class="chk"><input type="checkbox" id="loraCustomModem"> Ручные BW / SF / CR</label>
        <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;">
          <select id="loraBw"><option value="125">BW 125</option><option value="250">BW 250</option><option value="500">BW 500</option></select>
          <select id="loraSf"><option value="7">SF 7</option><option value="8">SF 8</option><option value="9">SF 9</option><option value="10">SF 10</option><option value="11">SF 11</option><option value="12">SF 12</option></select>
          <select id="loraCr"><option value="5">CR 4/5</option><option value="6">CR 4/6</option><option value="7">CR 4/7</option><option value="8">CR 4/8</option></select>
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
        <label>Пины SPI SX1262 (CS, DIO1, RST, BUSY, SCK, MISO, MOSI)</label>
        <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;">
          <input type="number" id="loraCsPin"><input type="number" id="loraDio1Pin">
          <input type="number" id="loraRstPin"><input type="number" id="loraBusyPin">
          <input type="number" id="loraSckPin"><input type="number" id="loraMisoPin">
          <input type="number" id="loraMosiPin">
        </div>
        <label>Пины усилителя FEM (PWR, CSD, RX_EN, TX_EN) / VEXT</label>
        <div style="display:grid;grid-template-columns:repeat(5,1fr);gap:4px;">
          <input type="number" id="loraFemPwrPin"><input type="number" id="loraFemCsdPin">
          <input type="number" id="loraFemRxPin"><input type="number" id="loraFemTxPin">
          <input type="number" id="loraVextPin">
        </div>
      </div>
      <div id="lora_band_2" style="display:none;">
        <div style="display:flex;gap:10px;flex-wrap:wrap;margin-top:4px;">
          <input type="checkbox" id="lora2Enabled" style="display:none;">
          <label class="chk" style="margin:0;"><input type="checkbox" id="lora2TxEnabled"> Передача TX #2</label>
          <label class="chk" style="margin:0;" title="Ретранслировать пакеты между 869 МГц и 433 МГц"><input type="checkbox" id="loraDualBridge"> Мост 869 ↔ 433</label>
        </div>
        <label>Чип модуля #2 / Частота (МГц) / Сдвиг (кГц)</label>
        <div style="display:grid;grid-template-columns:1.25fr 1fr 75px;gap:4px;">
          <select id="lora2ChipType" onchange="document.getElementById('lora2Enabled').checked=(this.value!='0');"><option value="0">0 - Нет (Выкл)</option><option value="1">SX1262</option><option value="2">E22-400M</option><option value="3">SX1278</option></select>
          <input type="number" step="0.001" id="lora2Freq" placeholder="433.075" oninput="updBandBtnLabels()">
          <input type="number" step="0.5" id="lora2FreqOffset" placeholder="0.0">
        </div>
        <label>Слот канала #2 / Пресет модема</label>
        <div style="display:grid;grid-template-columns:68px 1fr;gap:4px;">
          <input type="number" min="0" max="104" id="lora2ChanNum">
          <select id="lora2ModemPreset">
            <option value="0">LongFast (SF11 / BW250)</option>
            <option value="1">LongSlow (SF12 / BW125)</option>
            <option value="2">LongModerate (SF11 / BW125)</option>
            <option value="3">MediumFast (SF9 / BW250)</option>
            <option value="4">ShortFast (SF7 / BW250)</option>
            <option value="5">MediumSlow (SF10 / BW125)</option>
            <option value="6">ShortSlow (SF8 / BW250)</option>
            <option value="7">ShortTurbo (SF7 / BW500)</option>
          </select>
        </div>
        <label class="chk"><input type="checkbox" id="lora2CustomModem"> Ручные BW / SF / CR (#2)</label>
        <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;">
          <select id="lora2Bw"><option value="125">BW 125</option><option value="250">BW 250</option><option value="500">BW 500</option></select>
          <select id="lora2Sf"><option value="7">SF 7</option><option value="8">SF 8</option><option value="9">SF 9</option><option value="10">SF 10</option><option value="11">SF 11</option><option value="12">SF 12</option></select>
          <select id="lora2Cr"><option value="5">CR 4/5</option><option value="6">CR 4/6</option><option value="7">CR 4/7</option><option value="8">CR 4/8</option></select>
        </div>
        <label>TX (дБм) / TCXO / Ядро / RX Boost</label>
        <div style="display:grid;grid-template-columns:54px 1fr 1fr 1fr;gap:4px;">
          <input type="number" min="1" max="22" id="lora2TxPower">
          <select id="lora2Tcxo"><option value="1">1.8V</option><option value="2">2.4V</option><option value="3">3.0V</option><option value="4">3.3V</option><option value="0">ОТКЛ</option></select>
          <select id="lora2UseLdo"><option value="0">DC-DC</option><option value="1">LDO</option></select>
          <select id="lora2RxBoost"><option value="0">RX:ОТКЛ</option><option value="1">RX:ВКЛ</option><option value="2">RX:Авто</option></select>
        </div>
        <label>Пины SPI #2 (CS, DIO1, RST, BUSY, SCK=0 общая, MISO, MOSI)</label>
        <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;">
          <input type="number" id="lora2CsPin" placeholder="CS2"><input type="number" id="lora2Dio1Pin" placeholder="DIO1">
          <input type="number" id="lora2RstPin" placeholder="RST2"><input type="number" id="lora2BusyPin" placeholder="BUSY2">
          <input type="number" id="lora2SckPin" placeholder="SCK(0)"><input type="number" id="lora2MisoPin" placeholder="MISO">
          <input type="number" id="lora2MosiPin" placeholder="MOSI">
        </div>
        <label>Пины FEM #2 (PWR, CSD, RX_EN, TX_EN)</label>
        <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;">
          <input type="number" id="lora2FemPwrPin" placeholder="PWR"><input type="number" id="lora2FemCsdPin" placeholder="CSD">
          <input type="number" id="lora2FemRxPin" placeholder="RX_EN"><input type="number" id="lora2FemTxPin" placeholder="TX_EN">
        </div>
      </div>
      <div id="lora_band_ex_box"></div>
    </div>
    <div class="card">
      <h4>Транспорт MQTT (Одновременно с LoRa)</h4>
      <div style="font-size:12px;font-weight:700;color:#7dd3fc;">Брокер MQTT #1 (Основной / ONEmesh)</div>
      <div style="display:flex;gap:8px;flex-wrap:wrap;font-size:11.5px;">
        <label class="chk" style="margin:0;"><input type="checkbox" id="mqttEnabled"> Активен</label>
        <label class="chk" style="margin:0;"><input type="checkbox" id="mqttBridgeLora"> Мост</label>
        <label class="chk" style="margin:0;" title="Encryption Enabled (Шифрование канала)"><input type="checkbox" id="mcenc_0" checked> Шифр</label>
        <label class="chk" style="margin:0;" title="JSON Enabled (2/json/... для ONEmesh)"><input type="checkbox" id="mcjsn_0"> JSON</label>
        <label class="chk" style="margin:0;" title="TLS / SSL (порт 8883)"><input type="checkbox" id="mctls_0" onchange="if(this.checked&&document.getElementById('mqttPort').value=='1883')document.getElementById('mqttPort').value='8883';"> TLS</label>
        <label class="chk" style="margin:0;" title="Proxy to Client (проксирование чужих узлов LoRa↔MQTT)"><input type="checkbox" id="mcpxc_0" checked> Прокси-клиент</label>
      </div>
      <div style="display:grid;grid-template-columns:1.5fr 65px;gap:4px;margin-top:4px;">
        <input type="text" id="mqttServer" placeholder="mqtt.onemesh.ru">
        <input type="number" id="mqttPort" placeholder="1883">
      </div>
      <div style="display:grid;grid-template-columns:1fr 1fr 1.2fr;gap:4px;margin-top:4px;">
        <input type="text" id="mqttUser" placeholder="meshdev">
        <input type="text" id="mqttPass" placeholder="large4cats">
        <input type="text" id="mqttTopic" placeholder="msh/RU/###/#">
      </div>
      <div style="border-top:1px dashed #475569;margin:9px 0;padding-top:7px;">
        <div style="font-size:12px;font-weight:700;color:#7dd3fc;">Брокер MQTT #2 (Резервный / Meshtastic.org)</div>
        <div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:2px;font-size:11.5px;">
          <label class="chk" style="margin:0;"><input type="checkbox" id="mqtt2Enabled"> Активен</label>
          <label class="chk" style="margin:0;"><input type="checkbox" id="mqtt2BridgeLora"> Мост</label>
          <label class="chk" style="margin:0;"><input type="checkbox" id="mcenc_1" checked> Шифр</label>
          <label class="chk" style="margin:0;"><input type="checkbox" id="mcjsn_1"> JSON</label>
          <label class="chk" style="margin:0;"><input type="checkbox" id="mctls_1" onchange="if(this.checked&&document.getElementById('mqtt2Port').value=='1883')document.getElementById('mqtt2Port').value='8883';"> TLS</label>
          <label class="chk" style="margin:0;"><input type="checkbox" id="mcpxc_1" checked> Прокси-клиент</label>
        </div>
        <div style="display:grid;grid-template-columns:1.5fr 65px;gap:4px;margin-top:4px;">
          <input type="text" id="mqtt2Server" placeholder="mqtt.meshtastic.org">
          <input type="number" id="mqtt2Port" placeholder="1883">
        </div>
        <div style="display:grid;grid-template-columns:1fr 1fr 1.2fr;gap:4px;margin-top:4px;">
          <input type="text" id="mqtt2User" placeholder="meshdev">
          <input type="text" id="mqtt2Pass" placeholder="large4cats">
          <input type="text" id="mqtt2Topic" placeholder="msh/RU/#">
        </div>
      </div>
      <div style="border-top:1px dashed #475569;margin:9px 0;padding-top:7px;">
        <div style="font-size:12px;font-weight:700;color:#7dd3fc;">Брокер MQTT #3 / Локальный ESP32-хаб (Островной)</div>
        <div style="display:flex;gap:6px;align-items:center;flex-wrap:wrap;margin-top:3px;font-size:11.5px;">
          <select id="mqtt3Mode" style="flex:1;margin:0;">
            <option value="0">0 - Выкл</option>
            <option value="1">1 - Активен (Клиент ESP-хаба)</option>
            <option value="2">2 - Активен (Встроенный брокер TCP:1883)</option>
          </select>
          <label class="chk" style="margin:0;"><input type="checkbox" id="mqtt3BridgeLora"> Мост</label>
          <label class="chk" style="margin:0;"><input type="checkbox" id="mqtt3FailoverPrimary"> Failover</label>
          <label class="chk" style="margin:0;"><input type="checkbox" id="mcenc_2" checked> Шифр</label>
          <label class="chk" style="margin:0;"><input type="checkbox" id="mcjsn_2"> JSON</label>
          <label class="chk" style="margin:0;"><input type="checkbox" id="mcpxc_2" checked> Прокси-кл.</label>
        </div>
        <div style="display:grid;grid-template-columns:1.5fr 65px 1.1fr;gap:4px;margin-top:4px;">
          <input type="text" id="mqtt3Server" placeholder="IP внешнего ESP-хаба">
          <input type="number" id="mqtt3Port" placeholder="1883">
          <input type="text" id="mqtt3Topic" placeholder="msh/RU/#">
        </div>
      </div>

      <details style="margin-top:8px;background:#1e293b;border:1px solid #334155;border-radius:6px;padding:6px;">
        <summary style="cursor:pointer;color:#7dd3fc;font-size:12px;font-weight:700;">➕ Доп. брокеры MQTT #4, #5, #6 (с маршрутизацией Прокси)</summary>
        <div id="mqtt_ex6_box" style="margin-top:6px;"></div>
      </details>
      <div style="display:flex;gap:6px;align-items:center;margin-top:8px;" title="-1 (по умолчанию) = Только по хопам LoRa (до Hop Limit без геофильтра) | 0 = Без ограничений по дальности | > 0 (например 50, 100, 150) = Макс. радиус от вашей базы в км">
        <label style="margin:0;flex:1;">Макс. радиус MQTT от базы (км, -1=хопы, 0=все):</label>
        <input type="number" min="-1" max="20000" id="mqttMaxDistKm" value="-1" style="width:74px;margin:0;" title="-1 = Только по хопам LoRa | 0 = Без ограничений | >0 = Макс. радиус от базы в км">
      </div>
      <div style="border-top:1px dashed #475569;margin:9px 0 0 0;padding-top:7px;">
        <div style="font-size:12px;font-weight:700;color:#38bdf8;">DTN-архив (Store-and-Forward)</div>
        <div style="display:flex;gap:6px;align-items:center;margin-top:4px;">
          <label style="margin:0;flex:1;">Хранить спул (дней, 0=бессрочно, до 1095):</label>
          <input type="number" min="0" max="1095" id="dtnKeepDays" style="width:78px;margin:0;">
        </div>
        <label class="chk"><input type="checkbox" id="dtnAutoSyncMeet"> Автосинхронизация спула при встрече узлов</label>
      </div>
    </div>
  </div>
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
      <label>Зона установки внутренних датчиков (подпись на слайде)</label>
      <select id="weatherZone"><option value="0">Дом</option><option value="1">Улица</option><option value="2">Внутри</option><option value="3">Снаружи</option></select>
      <div style="border-top:1px solid #334155;margin-top:8px;padding-top:6px;">
        <b style="font-size:12px;color:#38bdf8;">Внешний дополнительный I2C-датчик (до 4 на линии) <span class="qbtn" onclick="showHelp('exti2c')" title="Справка по подключению кабеля 1-15 м и пинам SDA/SCL">?</span></b>
        <label title="Можно указать те же 17 / 18 (общая шина) или любую свободную пару GPIO (напр. 19 / 20 — включится отдельная линия 50 кГц для кабеля 1-15 м)">Пины линии I2C: SDA / SCL (0 = как у внутр.)</label>
        <div style="display:flex;gap:4px;">
          <input type="number" id="extI2cSda" placeholder="SDA (17 или 19)" title="Можно указать те же 17/18 или любую свободную пару GPIO (напр. 19/20)">
          <input type="number" id="extI2cScl" placeholder="SCL (18 или 20)" title="Можно указать те же 17/18 или любую свободную пару GPIO (напр. 19/20)">
        </div>
        <div id="ext_i2c_slots" style="margin-top:4px;"></div>
      </div>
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
        <input type="number" step="0.00000001" id="fixedLat" placeholder="Широта" onchange="document.getElementById('gpsPrecisionBits').value='32'">
        <input type="number" step="0.00000001" id="fixedLon" placeholder="Долгота" onchange="document.getElementById('gpsPrecisionBits').value='32'">
        <input type="number" step="1" id="fixedAlt" placeholder="Высота, м" style="width:95px;">
      </div>
      <button class="sec" type="button" onclick="getPhoneGeo()">Взять координаты из телефона</button>
      <label>Точность передачи GPS (Размытие координат)</label>
      <select id="gpsPrecisionBits"><option value="32">32 — Точно (до 1 м, без сдвига)</option><option value="16">16 — ~180 м</option><option value="14">14 — ~700 м</option><option value="13">13 — ~1.4 км (сетка Meshtastic)</option><option value="11">11 — ~5.8 км</option><option value="0">0 — Не передавать GPS</option></select>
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
    <div style="display:flex;gap:5px;flex-wrap:wrap;align-items:center;margin:6px 0;background:#1e293b;padding:6px;border-radius:5px;">
      <input type="text" id="ext_target" maxlength="48" placeholder="ID (!a1b2c374), MAC или IP" style="width:185px;margin:0;">
      <button type="button" class="ok" style="margin:0;padding:5px 9px;" onclick="pollExtSensorsNow(true)">🌡 Запрос датчика</button>
      <label class="chk" style="margin:0 0 0 4px;font-size:12px;" title="Фоновый автоопрос IP-датчиков самой платой ESP32"><input type="checkbox" id="ipAutoPollEnabled" onchange="saveIpPollCfg()"> Автоопрос (мин):</label>
      <input type="number" id="ipAutoPollMin" min="1" max="99" value="4" style="width:48px;margin:0;padding:4px;" onchange="this.value=Math.max(1,Math.min(99,parseInt(this.value)||4));saveIpPollCfg();">
      <span style="color:#94a3b8;font-size:12px;font-weight:700;">|</span>
      <button type="button" class="ok" style="margin:0;padding:5px 9px;" onclick="pullNodeDbWifi()">📶 Wi-Fi NodeDB</button>
      <button type="button" class="warn" style="margin:0;padding:5px 8px;" onclick="if(confirm('Удалить все MQTT/импортные узлы за пределами фильтра (не трогая LoRa, IP и избранные)?'))fetch('/api/purge_mqtt_nodes').then(()=>refreshState());" title="Удалить лишние MQTT-узлы (живой LoRa, IP-датчики и избранные узлы сохраняются)">🧹 Очистить MQTT</button>
      <button type="button" class="sec" style="margin:0 0 0 auto;padding:5px 8px;" onclick="exportNodeDbFile()">💾 Экспорт</button>
      <button type="button" class="sec" style="margin:0;padding:5px 8px;" onclick="document.getElementById('ndb_imp_f').click()">📂 Импорт</button>
      <input type="file" id="ndb_imp_f" accept=".json" style="display:none;" onchange="importNodeDbFile(this)">
    </div>
    <table>
      <thead><tr><th>Слайд</th><th>Длинное имя / Alias</th><th>Короткое имя</th><th style="width:42px;">Роль</th><th>ID / MAC</th><th>Канал</th><th style="width:92px;">Показания</th><th>RSSI / С/Ш</th><th>Был</th><th>Инфо</th><th style="width:74px;">Примечание</th></tr></thead>
      <tbody id="nodes_tbl"></tbody>
    </table>
  </div>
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
      <label>Чип дисплея / Цветность экрана</label>
      <div style="display:grid;grid-template-columns:1fr 1.2fr;gap:4px;">
        <select id="extDispChip"><option value="0">SSD1306</option><option value="1">SH1106 1.3"</option><option value="2">ST7789 TFT</option><option value="3">ST7735 TFT</option><option value="4">GC9A01 (Круглый 240×240)</option></select>
        <select id="extDispColors" title="Глубина цвета подключённого дисплея"><option value="0">1-бит (Монохром Ч/Б)</option><option value="1">4-бит (16 градаций)</option><option value="2">8-бит (256 цветов)</option><option value="3">16-бит (65K RGB565)</option></select>
      </div>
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
      <label>Резистивный тачскрин (Тип / Поворот / Пины)</label>
      <div style="display:flex;gap:4px;">
        <select id="touchType"><option value="0">Тач: ОТКЛ</option><option value="1">XPT2046 (SPI)</option><option value="2">4-пин (X/Y ADC)</option></select>
        <select id="touchRot" style="width:85px;"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select>
      </div>
      <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;margin-top:4px;">
        <input type="number" id="touchPin1" placeholder="CS / X+"><input type="number" id="touchPin2" placeholder="IRQ / Y+">
        <input type="number" id="touchPin3" placeholder="X-"><input type="number" id="touchPin4" placeholder="Y-">
      </div>
    </div>
    <div class="card">
      <h4>Карусель слайдов и Кнопка</h4>
      <label>Время показа слайда (0 = рандом 3..15 сек)</label>
      <input type="number" id="carouselSec">
      <label title="Нажмите (?) для просмотра полной таблицы 1..10 кликов и меню долгого нажатия">Пин кнопки (0 = PRG, 255 = выкл) <span class="qbtn" onclick="showHelp('btn')">?</span></label>
      <div style="display:flex;gap:6px;align-items:center;flex-wrap:wrap;">
        <input type="number" id="btnPin" style="width:70px;" title="GPIO кнопки управления (Heltec V3/V4 = 0)">
        <label class="chk" style="margin:0;" title="Авто (А) = слайды меняются по таймеру; Ручной (Р) = без листания всей карусели"><input type="checkbox" id="manualCarousel" onchange="syncManualMode()"> Ручной (Р)</label>
        <label class="chk" style="margin:0;" title="В ручном режиме чередовать Часы <-> Маскот <-> Аналоговые (3..15с)"><input type="checkbox" id="manualClockMode" onchange="syncManualMode()"> Как часы</label>
        <input type="number" id="manualClockRetMin" min="1" max="9" maxlength="1" value="2" style="width:36px;margin:0;padding:3px 4px;text-align:center;" title="Возврат к часам с других слайдов (1..9 мин, по умолч. 2)" onchange="this.value=Math.max(1,Math.min(9,parseInt(this.value)||2));syncManualMode();">
        <span style="font-size:11.5px;color:#94a3b8;">мин</span>
      </div>
      <label class="chk"><input type="checkbox" id="faceScreenEnabled"> Слайд 1: Живой маскот (сон 21-05)</label>
      <label class="chk"><input type="checkbox" id="statusScreenEnabled"> Слайд Джарвиса (рандом + диагн.)</label>
      <label class="chk"><input type="checkbox" id="clockScreenEnabled"> Слайд 2: Крупные часы + дата</label>
      <label class="chk"><input type="checkbox" id="ntpScreenEnabled"> Слайд 3: NTP-часы (GPS / NET)</label>
      <label class="chk"><input type="checkbox" id="wifiSlideEnabled"> Слайд Сети (Wi-Fi / AP или BLE)</label>
      <label class="chk"><input type="checkbox" id="batSlideEnabled"> Слайд Батареи (% / Вольты / Таймер АКБ)</label>
      <label class="chk"><input type="checkbox" id="nodesListSlideEnabled"> Слайд Ноды (4×2, крупный шрифт, время/сигнал)</label>
      <label class="chk"><input type="checkbox" id="loraInfoSlideEnabled"> Слайд LoRa Статус (@онлайн, канал, загрузка)</label>
      <div style="display:flex;align-items:center;justify-content:space-between;margin-top:6px;">
        <label class="chk" style="margin:0;"><input type="checkbox" id="netWeatherSlideEnabled"> Слайд Сетевой погоды</label>
        <button type="button" class="sec" style="margin:0;padding:2px 8px;font-size:11.5px;" onclick="openDetModal('weather')">Подробнее</button>
      </div>
      <div style="display:flex;align-items:center;justify-content:space-between;margin-top:6px;">
        <label class="chk" style="margin:0;"><input type="checkbox" id="analogClockScreenEnabled"> Слайд Аналоговых часов (со стрелками)</label>
        <button type="button" class="sec" style="margin:0;padding:2px 8px;font-size:11.5px;" onclick="openDetModal('analog')">Подробнее</button>
      </div>
      <label class="chk"><input type="checkbox" id="matrixStatusScreenEnabled"> Слайд Матрицы пиктограмм 3×4</label>
      <div style="display:flex;align-items:center;justify-content:space-between;margin-top:6px;">
        <label class="chk" style="margin:0;"><input type="checkbox" id="mapScreenEnabled"> Слайд Карты местности (захват)</label>
        <button type="button" class="sec" style="margin:0;padding:2px 8px;font-size:11.5px;" onclick="openDetModal('map')">Подробнее</button>
      </div>
      <div style="display:flex;align-items:center;justify-content:space-between;margin-top:6px;">
        <label class="chk" style="margin:0;"><input type="checkbox" id="radarScreenEnabled"> Слайд Радара (Поисковик + Компас)</label>
        <button type="button" class="sec" style="margin:0;padding:2px 8px;font-size:11.5px;" onclick="openDetModal('radar')">Подробнее</button>
      </div>
      <label class="chk"><input type="checkbox" id="chatScreenEnabled"> Слайд Чата (2xPRG = прочитано)</label>
      <label class="chk"><input type="checkbox" id="calScreenEnabled"> Слайд Календаря (месяц + праздники)</label>
      <div style="display:flex;align-items:center;justify-content:space-between;gap:6px;margin-top:6px;">
        <label class="chk" style="margin:0;"><input type="checkbox" id="launcherScreenEnabled"> Слайд-лаунчер 3×3</label>
        <input type="number" id="launcherBtnPin" style="width:92px;margin:0;padding:3px 5px;" placeholder="Пин (0=выкл)" title="Кнопка Лаунчера (пин GPIO, 0 = выкл)" oninput="if(document.getElementById('launcherBtnPin_r'))document.getElementById('launcherBtnPin_r').value=this.value;">
      </div>
    </div>
  </div>
</div>
<div class="panel" id="p4">
  <div class="card" style="margin-bottom:10px;">
    <h4>Кнопки управления (как у ТВ / Монитора: GPIO 1..48 или MCP23017 200..215)</h4>
    <label class="chk" style="margin:0 0 6px 0;"><input type="checkbox" id="btn5Mode"> Включить 5-кнопочный режим (PRG=Назад, Menu=Меню, Up/Down=Курсор/Звук, Launch=ОК)</label>
    <div style="display:grid;grid-template-columns:repeat(5,1fr);gap:4px;">
      <div><small style="color:#94a3b8;">Дубль PRG</small><input type="number" id="prgExtPin" placeholder="0 / 204" title="Программный дублёр PRG (без проводов к GPIO 0)"></div>
      <div><small style="color:#94a3b8;">Launch (ОК)</small><input type="number" id="launcherBtnPin_r" placeholder="33 / 200" title="Пин кнопки Лаунчера / ОК (синхр. с вкладкой Экраны)" oninput="document.getElementById('launcherBtnPin').value=this.value;"></div>
      <div><small style="color:#94a3b8;">Menu</small><input type="number" id="menuBtnPin" placeholder="0 / 201" title="Пин кнопки Меню"></div>
      <div><small style="color:#94a3b8;">Up (+)</small><input type="number" id="upBtnPin" placeholder="0 / 202" title="Пин кнопки Вверх / Громкость +"></div>
      <div><small style="color:#94a3b8;">Down (-)</small><input type="number" id="downBtnPin" placeholder="0 / 203" title="Пин кнопки Вниз / Громкость -"></div>
    </div>
  </div>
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
      <h4>Системные индикаторы (1-цв / 2-цв на 2 или 3 пина Общ±) и RGB-бар ИИ <span class="qbtn" onclick="showHelp('leds')" title="Справка по платам, пинам соответствия и 2-цветным LED">?</span></h4>
      <div id="sys_leds_grid" style="display:grid;grid-template-columns:repeat(auto-fit,minmax(225px,1fr));gap:6px;"></div>
      <label>RGB-бар ИИ: Режим / R (112) / G (113) / B (114)</label>
      <div style="display:grid;grid-template-columns:1.2fr 1fr 1fr 1fr;gap:4px;">
        <select id="rgbMode"><option value="0">Выкл</option><option value="1">Общ -</option><option value="2">Общ +</option></select>
        <input type="number" id="rgbRPin"><input type="number" id="rgbGPin"><input type="number" id="rgbBPin">
      </div>
    </div>
  </div>
</div>
<div class="panel" id="p5">
  <style>
    .win-drives { display: grid; grid-template-columns: repeat(4, 1fr); gap: 8px; margin-bottom: 10px; }
    @media (max-width: 680px) { .win-drives { grid-template-columns: 1fr; } }
    .win-drv { background: #1e293b; border: 1px solid #334155; border-radius: 6px; padding: 7px 9px; }
    .win-drv-top { display: flex; justify-content: space-between; align-items: center; font-size: 12px; color: #f8fafc; margin-bottom: 5px; }
    .win-bar-track { height: 14px; background: #e7d8c1; border: 1px solid #475569; border-radius: 3px; overflow: hidden; position: relative; }
    .win-bar-fill { height: 100%; background: #0284c7; transition: width 0.25s, background 0.25s; }
    .win-bar-pct { position: absolute; right: 5px; top: 0; line-height: 14px; font-size: 10.5px; font-weight: 700; color: #0f172a; }
  </style>
  <div class="card">
    <h4>Проводник и Память (SRAM / PSRAM / LittleFS / microSD)</h4>
    <div id="fs_stats" style="font-size:11.5px;color:#94a3b8;margin-bottom:6px;">Загрузка...</div>
    <div id="fs_bars" class="win-drives"></div>
    <div style="display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin-bottom:8px;background:#1e293b;padding:6px;border-radius:6px;">
      <select id="fs_drv" style="width:125px;margin:0;" onchange="fsCd('/')"><option value="lfs">LittleFS</option><option value="sd">microSD</option></select>
      <button type="button" class="sec" style="margin:0;padding:5px 9px;" onclick="fsUp()">⬆ Вверх</button>
      <b id="fs_path_lbl" style="color:#f8fafc;font-family:monospace;padding:0 6px;">/</b>
      <button type="button" class="warn" style="margin:0 0 0 auto;padding:5px 9px;" onclick="viewFs('/logs/error.log')">📋 error.log</button>
      <button type="button" class="sec" style="margin:0;padding:5px 9px;" onclick="fsMkdir()">+ Папка</button>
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
    <table>
      <thead><tr><th style="width:24px;"><input type="checkbox" onchange="fsToggleAll(this.checked)"></th><th>Имя</th><th>Тип</th><th style="width:76px;">Атрибуты</th><th>Размер</th><th>Действия</th></tr></thead>
      <tbody id="fs_tbl"></tbody>
    </table>
    <div id="fs_view_wrap" style="display:none;margin-top:8px;align-items:flex-start;gap:4px;width:100%;">
      <pre id="fs_view" style="width:calc(100% - 76px);max-width:calc(100vw - 96px);margin:0;max-height:240px;overflow-y:auto;overflow-x:hidden;white-space:pre-wrap;word-break:break-word;background:#0f172a;border:1px solid #334155;padding:8px;border-radius:5px;font-size:11px;-webkit-touch-callout:default;"></pre>
      <div id="fs_lines_col" style="width:70px;flex-shrink:0;max-height:240px;overflow:hidden;padding:8px 4px;font-family:monospace;font-size:11px;color:#64748b;text-align:right;user-select:none;-webkit-user-select:none;pointer-events:none;line-height:1.35;"></div>
    </div>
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
      <div style="display:flex;gap:5px;align-items:center;flex-wrap:wrap;margin-top:6px;">
        <label class="chk" style="margin:0;font-size:12px;"><input type="checkbox" id="pwrLogEnabled" checked> Лог (сут.):</label>
        <input type="number" id="pwrLogDays" min="1" max="200" value="30" style="width:48px;margin:0;padding:2px 4px;font-size:12px;" title="Срок хранения журнала питания (от 1 до 200 суток)">
        <select id="pwrLogMin" style="width:76px;margin:0;padding:2px 4px;font-size:11.5px;" title="Период записи телеметрии питания в журнал"><option value="0">По событ.</option><option value="15">15 мин</option><option value="30">30 мин</option><option value="60">60 мин</option><option value="90">90 мин</option><option value="120">120 мин</option></select>
        <button type="button" class="sec" style="margin:0;padding:3px 7px;font-size:11px;" onclick="showTab(5);fsCd('/logs');viewFs('/logs/power_log.csv')">Журнал</button>
      </div>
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
      <label>Звук I2S MAX98357A (BCLK / LRC / DIN / Общ. громк.%)</label>
      <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;">
        <input type="number" id="i2sBclkPin" placeholder="38"><input type="number" id="i2sLrcPin" placeholder="39"><input type="number" id="i2sDinPin" placeholder="40"><input type="number" id="audioVolPct" placeholder="75%">
      </div>
      <label>Каналы громкости (%): Будильник / Система / Джарвис / Музыка (USB/SD)</label>
      <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;">
        <input type="number" min="0" max="100" id="volAlarmPct" placeholder="90" title="Будильник и Таймер (%)">
        <input type="number" min="0" max="100" id="volSysPct" placeholder="70" title="Системные звуки и уведомления (%)">
        <input type="number" min="0" max="100" id="volAiPct" placeholder="80" title="Голосовые ответы Джарвиса ИИ (%)">
        <input type="number" min="0" max="100" id="volMusicPct" placeholder="75" title="Музыка / USB-поток / Радио / MP3 (%)">
      </div>
      <label class="chk"><input type="checkbox" id="alarmEnabled"> Будильник (Час / Мин / Текст / Пищалка)</label>
      <div style="display:flex;gap:4px;"><input type="number" min="0" max="23" id="alarmHour" style="width:55px;" placeholder="07" title="Часы (0..23)"><input type="number" min="0" max="59" id="alarmMin" style="width:55px;" placeholder="30" title="Минуты (0..59)"><input type="text" id="alarmText" placeholder="Доброе утро!" title="Текст сообщения будильника"><input type="number" min="0" max="255" id="buzzerPin" style="width:55px;" placeholder="0" title="GPIO пищалки будильника (0 = выкл)"></div>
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
      <div style="display:flex;gap:4px;margin-top:2px;"><input type="text" id="ntpPool" placeholder="ru.pool.ntp.org, ntp.ix.ru, pool.ntp.org" title="Серверы точного времени через запятую — при сбое одного опрашивается следующий"><input type="number" step="0.5" min="-12" max="14" id="gmtOffsetSec" style="width:90px;" placeholder="+5" onchange="fetch('/api/tz?s='+Math.round((parseFloat(this.value.replace(',','.'))||0)*3600)).then(()=>refreshState());" title="Сдвиг часового пояса от Гринвича в часах (-12..+14)"></div>
      <div style="display:flex;gap:8px;"><label class="chk" title="Раздавать точное время по локальной сети как UDP NTP-сервер"><input type="checkbox" id="ntpServerEnabled"> NTP-сервер</label><label class="chk" title="Переключить единицы измерения на °F, inHg и футы"><input type="checkbox" id="imperialUnits"> °F/inHg</label></div>
      <label title="Прокси-шлюз для выхода MQTT/погоды в сетях с ограничениями">Прокси-шлюз (HTTP / HTTPS / SOCKS4 / SOCKS5)</label>
      <div style="display:grid;grid-template-columns:1.1fr 1.3fr 65px;gap:4px;">
        <select id="proxyType"><option value="0">Выкл</option><option value="1">HTTP/HTTPS</option><option value="2">SOCKS4</option><option value="3">SOCKS5</option></select>
        <input type="text" id="proxyHost" placeholder="IP / Хост прокси">
        <input type="number" id="proxyPort" placeholder="1080">
      </div>
      <div style="display:flex;gap:4px;margin-top:4px;">
        <input type="text" id="proxyUser" placeholder="Логин прокси (опц.)">
        <input type="password" id="proxyPass" placeholder="Пароль прокси (опц.)">
      </div>
      <div style="display:flex;gap:6px;flex-wrap:wrap;margin-top:4px;font-size:11px;background:#1e293b;padding:5px;border-radius:5px;">
        <span style="color:#94a3b8;">Через прокси:</span>
        <label class="chk" style="margin:0;"><input type="checkbox" class="prx-rt" data-bit="1">MQ1</label>
        <label class="chk" style="margin:0;"><input type="checkbox" class="prx-rt" data-bit="2">MQ2</label>
        <label class="chk" style="margin:0;"><input type="checkbox" class="prx-rt" data-bit="4">MQ3</label>
        <label class="chk" style="margin:0;"><input type="checkbox" class="prx-rt" data-bit="8">MQ4</label>
        <label class="chk" style="margin:0;"><input type="checkbox" class="prx-rt" data-bit="16">MQ5</label>
        <label class="chk" style="margin:0;"><input type="checkbox" class="prx-rt" data-bit="32">MQ6</label>
        <label class="chk" style="margin:0;"><input type="checkbox" class="prx-rt" data-bit="64">Вся погода</label>
        <label class="chk" style="margin:0;"><input type="checkbox" class="prx-rt" data-bit="128">Карты</label>
      </div>
      <details style="margin-top:6px;background:#1e293b;border:1px solid #334155;border-radius:6px;padding:6px;">
        <summary style="cursor:pointer;color:#38bdf8;font-size:12px;font-weight:700;">🔌 10 слотов периферии по шинам (UART / I2C / SPI / I2S / Расширители) <span class="qbtn" onclick="event.stopPropagation();showHelp('wired')">?</span></summary>
        <div id="bus_slots10_box" style="margin-top:6px;"></div>
      </details>
      <details style="margin-top:6px;background:#1e293b;border:1px solid #334155;border-radius:6px;padding:6px;">
        <summary style="cursor:pointer;color:#4ade80;font-size:12px;font-weight:700;" title="Через 8-портовый USB-OTG хаб. Внимание: жёсткий диск HDD подключать ТОЛЬКО с внешним питанием 5В 2А!">🔌 8 портов USB-OTG Хаба (Флешка/HDD, Принтер, Камера, Модем)</summary>
        <div id="usb_hub8_box" style="margin-top:6px;"></div>
      </details>
    </div>
  </div>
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
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:560px;max-height:92vh;overflow-y:auto;padding:14px;color:#f8fafc;font-size:12.5px;" onclick="event.stopPropagation()">
    <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:6px;">
      <div style="display:flex;align-items:center;gap:6px;">
        <h4 style="margin:0;color:#38bdf8;">Узел: <span id="ni_title"></span></h4>
        <button type="button" style="margin:0;padding:1px 6px;background:transparent;border:1px solid #334155;color:#64748b;font-size:11px;border-radius:4px;" title="Удалить узел из базы" onclick="deleteCurNode()">🗑</button>
      </div>
      <button class="ok" style="margin:0;padding:4px 9px;" onclick="openNodeDm()">✉️ Приватное сообщение</button>
    </div>
    <div id="ni_body" style="background:#0f172a;border:1px solid #334155;border-radius:6px;padding:8px;margin-bottom:6px;line-height:1.45;"></div>
    <div style="display:flex;gap:10px;flex-wrap:wrap;margin-bottom:6px;background:#0f172a;padding:6px 8px;border-radius:6px;border:1px solid #334155;">
      <label class="chk" style="margin:0;"><input type="checkbox" id="ni_fav" onchange="saveNodeAlias()"> ⭐ Избранное</label>
      <label class="chk" style="margin:0;"><input type="checkbox" id="ni_mut" onchange="saveNodeAlias()"> 🔇 Без уведомлений</label>
      <label class="chk" style="margin:0;"><input type="checkbox" id="ni_ign" onchange="saveNodeAlias()"> 🚫 Игнорировать</label>
      <button type="button" class="sec" style="margin:0 0 0 auto;padding:2px 8px;" onclick="toggleNodeQr()">QR-код</button>
    </div>
    <div style="display:flex;gap:4px;margin-bottom:4px;">
      <input type="text" id="ni_sn" maxlength="4" style="width:68px;" placeholder="Кратк." title="Короткое имя (до 4 символов)">
      <input type="text" id="ni_alias" maxlength="32" placeholder="Отображаемое имя (Alias)">
      <button class="ok" style="margin:0;" onclick="saveNodeAlias()">Сохранить</button>
    </div>
    <input type="text" id="ni_note" maxlength="255" placeholder="Личная заметка (до 255 символов)..." style="margin-bottom:4px;">
    <div style="display:grid;grid-template-columns:1fr 1fr;gap:4px;margin-bottom:6px;">
      <select id="ni_zone" title="Метка зоны отображения на экране"><option value="0">Без метки</option><option value="1">(дом)</option><option value="2">(улица)</option><option value="3">(внутри)</option><option value="4">(снаружи)</option><option value="5">(внешний)</option></select>
      <select id="ni_bridge" title="Режим трансляции данных"><option value="0">Только локально</option><option value="1">В LoRa (из Wi-Fi/BLE)</option><option value="2">Из LoRa (в Wi-Fi/MQTT)</option><option value="3">Двусторонний (LoRa ↔ Wi-Fi)</option></select>
    </div>
    <div style="display:flex;gap:8px;flex-wrap:wrap;align-items:stretch;margin-bottom:6px;">
      <div style="position:relative;width:250px;height:250px;flex-shrink:0;">
        <canvas id="ni_minimap" width="250" height="250" style="width:250px;height:250px;background:#0f172a;border:1px solid #334155;border-radius:6px;display:block;"></canvas>
        <div style="position:absolute;right:6px;top:6px;display:flex;gap:4px;">
          <button type="button" class="sec" style="margin:0;padding:2px 8px;" onclick="zoomNodeMap(1)">+</button>
          <button type="button" class="sec" style="margin:0;padding:2px 8px;" onclick="zoomNodeMap(-1)">−</button>
        </div>
      </div>
      <div id="ni_qr_box" style="display:none;flex:1;min-width:210px;background:#fff;color:#0f172a;padding:8px;border-radius:6px;flex-direction:column;align-items:center;justify-content:center;text-align:center;"></div>
    </div>
    <div id="ni_q_st" style="font-size:11.5px;color:#fbbf24;margin-bottom:4px;">Запросы в эфир (want_response):</div>
    <div style="display:grid;grid-template-columns:repeat(auto-fit,minmax(135px,1fr));gap:4px;">
      <button class="sec" style="margin:0;padding:4px 7px;font-size:11.5px;" onclick="qNode(1)">👤 Профиль</button>
      <button class="sec" style="margin:0;padding:4px 7px;font-size:11.5px;" onclick="qNode(2)">📍 Местоположение</button>
      <div style="display:flex;gap:2px;"><button class="sec" style="margin:0;padding:4px 6px;flex:1;font-size:11.5px;" onclick="qNode(3)">🛤 Трассировка</button><button type="button" id="btn_show_tr" class="ok" style="display:none;margin:0;padding:4px 6px;font-size:11px;" onclick="showNodeDiagView('trace')">Показать</button></div>
      <div style="display:flex;gap:2px;"><button class="sec" style="margin:0;padding:4px 6px;flex:1;font-size:11.5px;" onclick="showNodeDiagView('sig')">📶 Сигнал</button><button type="button" class="ok" style="margin:0;padding:4px 6px;font-size:11px;" onclick="showNodeDiagView('sig')">Показать</button></div>
      <div style="display:flex;gap:2px;"><button class="sec" style="margin:0;padding:4px 6px;flex:1;font-size:11.5px;" onclick="qNode(5)">🔋 Передача/АКБ</button><button type="button" id="btn_show_pw" class="ok" style="margin:0;padding:4px 6px;font-size:11px;" onclick="showNodeDiagView('pwr')">Показать</button></div>
      <button class="sec" style="margin:0;padding:4px 7px;font-size:11.5px;" onclick="qNode(4)">🌡 Окружение</button>
      <button class="sec" style="margin:0;padding:4px 7px;font-size:11.5px;" onclick="qNode(7)">💨 Воздух (IAQ)</button>
      <button class="sec" style="margin:0;padding:4px 7px;font-size:11.5px;" onclick="qNode(6)">👥 Соседи</button>
    </div>
    <div id="ni_diag_box" style="display:none;margin-top:6px;background:#020617;border:1px solid #38bdf8;border-radius:6px;padding:8px;"></div>
    <div id="ni_nb_box" style="display:none;margin-top:6px;background:#0f172a;border:1px solid #334155;border-radius:6px;padding:8px;">
      <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:5px;">
        <b style="color:#38bdf8;font-size:12px;" id="ni_nb_hdr">Соседи из памяти узла:</b>
        <button type="button" class="ok" style="margin:0;padding:3px 8px;font-size:11.5px;" onclick="exportIpNeighborsJson()">💾 Экспорт в JSON</button>
      </div>
      <div id="ni_nb_list" style="max-height:150px;overflow-y:auto;font-size:11.5px;line-height:1.45;"></div>
    </div>
    <button class="warn" style="margin-top:8px;width:100%;" onclick="document.getElementById('nodeInfoModal').style.display='none'">Закрыть</button>
  </div>
</div>
<div id="geoMapModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.9);z-index:1004;align-items:center;justify-content:center;padding:12px;">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:820px;padding:12px;">
    <div style="display:flex;flex-wrap:wrap;gap:6px;justify-content:space-between;align-items:center;margin-bottom:8px;">
      <b style="color:#38bdf8;">Карта нод Meshtastic</b>
      <div style="display:flex;flex-wrap:wrap;gap:4px;">
        <button id="btn_cap_map" class="ok" style="margin:0;padding:5px 9px;" onclick="toggleMapCapture()">Захват области</button>
        <button type="button" class="sec" style="margin:0;padding:5px 8px;" onclick="document.getElementById('gpx_imp_f').click()" title="Загрузить путевые точки и треки (.gpx) из Навитела / OsmAnd">📥 GPX</button>
        <button type="button" class="sec" style="margin:0;padding:5px 8px;" onclick="exportNodesGpx()" title="Скачать все ноды и путевые точки в формат .gpx для Навитела / OsmAnd">💾 GPX</button>
        <input type="file" id="gpx_imp_f" accept=".gpx,.xml" style="display:none;" onchange="importNodesGpx(this)">
        <select id="map_prov" style="width:115px;margin:0;" onchange="renderGeoMap()"><option value="osm">OpenStreetMap</option><option value="google">Google</option><option value="yandex">Яндекс</option><option value="topo">OpenTopoMap</option></select>
        <select id="map_layer" style="width:105px;margin:0;" onchange="renderGeoMap()"><option value="m">Схема</option><option value="s">Спутник</option><option value="y">Гибрид</option><option value="p">Карта высот</option></select>
        <button class="warn" style="margin:0;padding:5px 10px;" onclick="closeGeoMap()">Закрыть</button>
      </div>
    </div>
    <div style="position:relative;width:100%;height:380px;">
      <div id="geo_map_box" style="width:100%;height:100%;background:#0f172a;border:1px solid #334155;border-radius:6px;"></div>
      <div id="map_reticle" style="display:none;pointer-events:none;position:absolute;inset:0;z-index:800;align-items:center;justify-content:center;">
        <div style="width:144px;height:144px;border:2px dashed #38bdf8;box-shadow:0 0 0 9999px rgba(15,23,42,.35);position:relative;display:flex;align-items:center;justify-content:center;">
          <div style="width:140px;height:140px;border:2px dashed #38bdf8;border-radius:50%;position:absolute;"></div>
          <div style="width:216px;height:108px;border:2px solid #fbbf24;position:absolute;"></div>
          <span style="font-size:10px;color:#38bdf8;background:rgba(15,23,42,.85);padding:1px 4px;position:absolute;top:-16px;left:0;">TFT □ / Круг ○ / OLED ▭</span>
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
    <div style="display:flex;gap:6px;margin-top:8px;"><input type="text" id="pin_q" value="Heltec WiFi LoRa 32 V4 pinout"><button class="ok" style="margin:0;" onclick="searchPinout('ya')">Яндекс</button><button class="ok" style="margin:0;" onclick="searchPinout('go')">Google</button></div>
  </div>
</div>
<div id="impModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.9);z-index:1007;align-items:center;justify-content:center;padding:12px;" onclick="this.style.display='none'">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:440px;padding:14px;color:#f8fafc;font-size:13px;" onclick="event.stopPropagation()">
    <h4 style="margin:0 0 8px;color:#38bdf8;">Выбор вкладок для импорта настроек</h4>
    <div style="font-size:11.5px;color:#94a3b8;margin-bottom:8px;">Отметьте только те разделы, которые нужно перенести из архива (остальные настройки текущей платы не изменятся):</div>
    <div id="imp_tabs_list" style="background:#0f172a;border:1px solid #334155;border-radius:6px;padding:8px;margin-bottom:8px;"></div>
    <div style="display:flex;gap:6px;justify-content:space-between;">
      <button type="button" class="sec" style="margin:0;" onclick="document.querySelectorAll('.imp-cb').forEach(c=>c.checked=true)">Все</button>
      <button type="button" class="sec" style="margin:0;" onclick="document.querySelectorAll('.imp-cb').forEach(c=>c.checked=false)">Снять все</button>
      <button type="button" class="ok" style="margin:0 0 0 auto;" onclick="applySelectedImport()">Применить выбранные</button>
      <button type="button" class="warn" style="margin:0;" onclick="document.getElementById('impModal').style.display='none'">Отмена</button>
    </div>
  </div>
</div>
<div id="detModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.9);z-index:1010;align-items:center;justify-content:center;padding:12px;" onclick="this.style.display='none'">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:520px;max-height:92vh;overflow-y:auto;padding:14px;color:#f8fafc;font-size:13px;" onclick="event.stopPropagation()">
    <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;">
      <h4 style="margin:0;color:#38bdf8;" id="dm_title">Настройка слайда</h4>
      <button type="button" class="sec" style="margin:0;padding:4px 9px;" onclick="document.getElementById('detModal').style.display='none'">✕</button>
    </div>
    <div id="dm_body"></div>
    <div style="display:flex;gap:6px;margin-top:10px;border-top:1px solid #334155;padding-top:8px;">
      <button type="button" class="ok" style="flex:1;margin:0;" onclick="applyDetModal()">ОК</button>
      <button type="button" class="sec" style="flex:1;margin:0;" onclick="document.getElementById('detModal').style.display='none'">Отмена</button>
      <button type="button" class="warn" style="flex:1;margin:0;" onclick="resetDetModal()">Сбросить</button>
    </div>
  </div>
</div>
<div id="adcQuickModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.9);z-index:1009;align-items:center;justify-content:center;padding:12px;" onclick="this.style.display='none'">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:420px;padding:14px;color:#f8fafc;font-size:13px;" onclick="event.stopPropagation()">
    <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;">
      <h4 style="margin:0;color:#38bdf8;" id="aq_title">Настройка канала АЦП</h4>
      <button type="button" class="warn" style="margin:0;padding:4px 10px;" onclick="document.getElementById('adcQuickModal').style.display='none'">Закрыть</button>
    </div>
    <div id="aq_body"></div>
    <button type="button" class="ok" style="width:100%;margin-top:10px;" onclick="applyAdcQuick()">⚡ Применить и синхронизировать</button>
  </div>
</div>
<div id="extSensModal" style="display:none;position:fixed;inset:0;background:rgba(15,23,42,.9);z-index:1008;align-items:center;justify-content:center;padding:12px;" onclick="this.style.display='none'">
  <div style="background:#1e293b;border:1px solid #38bdf8;border-radius:10px;width:100%;max-width:560px;padding:14px;color:#f8fafc;font-size:13px;" onclick="event.stopPropagation()">
    <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;">
      <h4 style="margin:0;color:#38bdf8;" id="esm_title">Опрос внешнего датчика</h4>
      <button type="button" class="warn" style="margin:0;padding:4px 10px;" onclick="document.getElementById('extSensModal').style.display='none'">Закрыть</button>
    </div>
    <div id="esm_body" style="background:#0f172a;border:1px solid #334155;border-radius:6px;padding:10px;line-height:1.5;font-size:12.5px;"></div>
    <div id="esm_form" style="display:none;margin-top:6px;background:#0f172a;border:1px solid #334155;border-radius:6px;padding:8px;">
      <div style="display:flex;gap:5px;flex-wrap:wrap;margin-bottom:6px;">
        <input type="text" id="esm_ln" maxlength="24" placeholder="Длинное имя" style="flex:1;min-width:130px;margin:0;">
        <input type="text" id="esm_sn" maxlength="4" placeholder="Кратк." style="width:62px;margin:0;" title="Короткое имя (до 4 симв.)">
        <select id="esm_rl" style="width:125px;margin:0;" title="Роль узла">
          <option value="0">CLIENT</option><option value="1">CLIENT_MUTE</option><option value="2">ROUTER</option><option value="4">REPEATER</option><option value="5">TRACKER</option><option value="6" selected>SENSOR</option><option value="7">TAK</option><option value="8">CLIENT_HIDDEN</option><option value="9">LOST_AND_FOUND</option>
        </select>
      </div>
      <div style="display:flex;gap:6px;flex-wrap:wrap;align-items:center;">
        <span style="font-size:11.5px;color:#94a3b8;" id="esm_proto_badge">Движок: автоопределение</span>
        <button type="button" id="btn_commit_ext" class="ok" style="margin:0 0 0 auto;padding:5px 10px;" onclick="commitPendingExtRec()">➕ Добавить / обновить</button>
      </div>
    </div>
    <div style="display:flex;justify-content:space-between;align-items:center;margin:8px 0 4px 0;">
      <span style="font-size:11.5px;color:#94a3b8;">Лог обмена (HTTP / Protobuf):</span>
      <div style="display:flex;gap:5px;">
        <button type="button" class="sec" style="margin:0;padding:3px 8px;font-size:11px;" onclick="copyExtPollLog()">📋 Копировать</button>
        <button type="button" class="sec" style="margin:0;padding:3px 8px;font-size:11px;" onclick="dlExtPollLog()">💾 Скачать .txt</button>
      </div>
    </div>
    <pre id="esm_log" style="margin:0;max-height:185px;overflow-y:auto;background:#020617;border:1px solid #334155;border-radius:5px;padding:7px;font-family:monospace;font-size:11px;color:#cbd5e1;white-space:pre-wrap;"></pre>
  </div>
</div>
<script>

const fields = [
  'radio24Mode','wifiTxPower','wifiLongRange','manualCarousel','manualClockMode','manualClockRetMin','wifiSsid','wifiPass','ntpPool','gmtOffsetSec','ntpServerEnabled','imperialUnits',
  'mascotEmotion','mascotPhrase','buzzerPin','alarmEnabled','alarmHour','alarmMin','alarmText',
  'aiGatewayEnabled','pcHostIp','aiName','koboldPort','bridgePort','forwardLoraToVoice','relay1Pin','relay1Name','relay2Pin','relay2Name',
  'gpsEnabled','gpsPwrPin','gpsRxPin','gpsTxPin','coordSource','fixedLat','fixedLon','fixedAlt','gpsPrecisionBits',
  'sensorBaroModel','sensorHumModel','sensorLightModel','sensorLightPin','sensorWindModel','sensorWindPin','sensorLiqModel','sensorLiqPin1','sensorLiqPin2','tankEmptyCm','sensorDs18Pin','tempOffset','sensorSdaPin','sensorSclPin','extI2cSda','extI2cScl',
  'loraEnabled','loraTxEnabled','loraUseLdo','loraFreq','loraFreqOffset','loraChanNum','loraCustomModem','loraModemPreset','loraBw','loraSf','loraCr','loraRole','loraRebroadcast','loraHopLimit','loraBeaconSec','loraPosSec','loraTelMin','ipAutoPollEnabled','ipAutoPollMin','loraUnlicensed','loraOkToMqtt','loraChanUplink','loraChanDownlink','loraTxPower','loraTcxo','loraRxBoost','loraLdro',
  'loraCsPin','loraDio1Pin','loraRstPin','loraBusyPin','loraSckPin','loraMisoPin','loraMosiPin','loraFemPwrPin','loraFemCsdPin','loraFemRxPin','loraFemTxPin','loraVextPin','nodeShortName','nodeLongName','loraChanName','loraChanPsk','loraPrivKey','loraPubKey','loraAllowLegacyDm',
  'mqttEnabled','mqttServer','mqttPort','mqttUser','mqttPass','mqttTopic','mqttBridgeLora',
  'internalOledEnabled','internalOledMirror','internalOledBrightness','nightDimPct','extDispBus','extDispChip','extDispColors','mapCropShape','mapSnapZoom','extDispW','extDispH','extDispBrightness','extDispSdaMosi','extDispSclSclk','extDispCs','extDispDc','extDispRst','extDispBl',
  'hwPresetId','btnPin','btn5Mode','prgExtPin','menuBtnPin','upBtnPin','downBtnPin','launcherBtnPin','launcherScreenEnabled','touchType','touchPin1','touchPin2','touchPin3','touchPin4','touchRot','carouselSec','faceScreenEnabled','statusScreenEnabled','clockScreenEnabled','ntpScreenEnabled','wifiSlideEnabled','batSlideEnabled','nodesListSlideEnabled','loraInfoSlideEnabled','chatScreenEnabled','calScreenEnabled',
  'ledLoraPin','ledTimerPin','ledTempPin','ledAlarmPin','ledNet24Pin','ledGpsPin','ledMqttPin','rgbMode','rgbRPin','rgbGPin','rgbBPin',
  'usbDetectPin','solarAdcPin','solarMaxV','batAdcPin','batDivMult','batProfile','pwrLogEnabled','pwrLogDays','pwrLogMin','ledNormPct','ledErrPct',
  'uiLang','apSsid','guestPortalEnabled','adminKey','adminRssiMin','pca9685Enabled','mcp23017Enabled',
  'ledWifiPin','ledBlePin','ledUsbPin','ledChgPin','ledBatPin','ledAiPin','ledNetPin','ledExtBatPin','ledSolarPin','solarMode','solarLuxMult',
  'tftCropX','tftCropY','tftCropW','tftCropH','tftZoomPct','intOledSleepMode','weatherZone',
  'i2sBclkPin','i2sLrcPin','i2sDinPin','audioVolPct','volAlarmPct','volSysPct','volAiPct','volMusicPct','sdCsPin',
  'netWeatherSlideEnabled','analogClockScreenEnabled','analogSecHand','analogSkin','analogShape','analogBoxPos','analogTopFmt','analogBotFmt','analogLeftFmt','analogRightFmt',
  'matrixStatusScreenEnabled','mapScreenEnabled','radarScreenEnabled','radarScaleM','radarFilter','radarMapBg',
  'compassModel','magDeclination','magMountOffset','extBatEnabled','extBatAdcPin','extBatDivMult',
  'proxyType','proxyHost','proxyPort','proxyUser','proxyPass',
  'mqttMaxDistKm','dtnKeepDays','dtnAutoSyncMeet','mqtt2Enabled','mqtt2BridgeLora','mqtt2Server','mqtt2Port','mqtt2User','mqtt2Pass','mqtt2Topic',
  'mqtt3Mode','mqtt3BridgeLora','mqtt3FailoverPrimary','mqtt3Server','mqtt3Port','mqtt3User','mqtt3Pass','mqtt3Topic',
  'wiredNetMode','ethCsPin','ethIntPin','ethRstPin','usbNetMode',
  'lora1ChipType','lora2Enabled','lora2TxEnabled','lora2UseLdo','loraDualBridge','lora2ChipType','lora2Role','lora2Rebroadcast','lora2BeaconSec','lora2PosSec','lora2TelMin','lora2ChanName','lora2ChanPsk','lora2ChanUplink','lora2ChanDownlink','lora2OkToMqtt','lora2Freq','lora2FreqOffset','lora2ChanNum','lora2CustomModem','lora2ModemPreset','lora2Bw','lora2Sf','lora2Cr','lora2TxPower','lora2Tcxo','lora2RxBoost','lora2Ldro',
  'lora2CsPin','lora2Dio1Pin','lora2RstPin','lora2BusyPin','lora2SckPin','lora2MisoPin','lora2MosiPin','lora2FemPwrPin','lora2FemCsdPin','lora2FemRxPin','lora2FemTxPin'
];
function switchLoraBandTab(b){
  for(let k=1;k<=6;k++){
    ['lora_band_'+k,'user_band_'+k].forEach(id=>{const e=document.getElementById(id);if(e)e.style.display=(b===k)?'block':'none';});
    ['btn_lband_'+k,'btn_uband_'+k].forEach(id=>{const e=document.getElementById(id);if(e)e.classList.toggle('active',b===k);});
  }
}
function updBandBtnLabels(){
  const c1=(document.getElementById('lora1ChipType')?.value||'0')!=='0';
  const c2=(document.getElementById('lora2ChipType')?.value||'0')!=='0';
  const f1=Math.floor(parseFloat(document.getElementById('loraFreq')?.value)||0);
  const f2=Math.floor(parseFloat(document.getElementById('lora2Freq')?.value)||0);
  ['btn_lband_1','btn_uband_1'].forEach(id=>{const e=document.getElementById(id);if(e)e.innerText=(c1&&f1>0)?('#1:'+f1):'#1';});
  ['btn_lband_2','btn_uband_2'].forEach(id=>{const e=document.getElementById(id);if(e)e.innerText=(c2&&f2>0)?('#2:'+f2):'#2';});
  for(let k=3;k<=6;k++){
    const ck=(document.getElementById('rx_ct_'+(k-3))?.value||'0')!=='0';
    const fk=Math.floor(parseFloat(document.getElementById('rx_fq_'+(k-3))?.value)||0);
    const lbl=(ck&&fk>0)?('#'+k+':'+fk):('#'+k);
    ['btn_lband_'+k,'btn_uband_'+k].forEach(id=>{const e=document.getElementById(id);if(e)e.innerText=lbl;});
  }
}

window.helpDb = {
  bus: '<b>Шины периферии и свободные пины (ESP32-S3 / C3 / Classic):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>I2C-0 (по умолч.):</b> Heltec V3/V4 = <code>SDA 17, SCL 18</code>; S3 Mini/C3 = <code>8, 9</code>; Classic = <code>21, 22</code>. Адреса: <code>PCA9685 (0x40..0x43)</code>, <code>MCP23017 (0x20..0x27)</code>.</li>' +
    '<li><b>SPI-2 (HSPI):</b> занят радиомодулем SX1262 (<code>SCK 9, MISO 11, MOSI 10</code> на Heltec). Не занимать без смены CS!</li>' +
    '<li><b>SPI-1 (FSPI — свободная линия для экранов/расширителей):</b> Heltec V4 = <code>MOSI 45, SCLK 47, CS 48</code>; S3 Mini = <code>35, 36, 37</code>; Classic = <code>13, 14, 15</code>.</li></ul>',
  pins: '<b>Универсальная распиновка GPIO (0 или 255 = выкл):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>Heltec V4 / V3 (ESP32-S3):</b> ADC1: <code>1..7</code>; цифровые: <code>19, 20, 33..35, 37..42, 45..48</code>. Не трогать: <code>26..32</code> (Flash/PSRAM).</li>' +
    '<li><b>ESP32-S3 Mini / SuperMini:</b> свободные: <code>1..21, 33..45</code> (встроенный RGB LED часто на <code>48</code> или <code>21</code>).</li>' +
    '<li><b>ESP32-C3 SuperMini:</b> ADC: <code>0..4</code>; цифровые: <code>5..10, 20, 21</code> (встроенный LED на <code>8</code>). Не трогать: <code>11..17</code> (Flash).</li>' +
    '<li><b>Классический ESP32:</b> лучшие I/O: <code>4, 13, 14, 16..19, 21..23, 25..27, 32, 33</code>. Только вход: <code>34..39</code>.</li>' +
    '<li><b>Получение метео с ноды Meshtastic по Wi-Fi (IP):</b><br>• <b>По умолчанию (Protobuf HTTP):</b> работает сразу без доп. настроек (мешка шлёт данные при скачке температуры или по таймеру `Environment update interval`).<br>• <b>Прямой JSON (<code>/json/report</code>):</b> в приложении/веб-интерфейсе мешки откройте <i>Модули → MQTT → JSON Enabled = ВКЛ</i> (работает при подключении к брокеру MQTT).<br>• <b>Локальный UDP Broadcast:</b> включается в настройках <i>Сеть (Network) → UDP Broadcast = ВКЛ</i>.</li></ul>',
  i2c: '<b>Общая шина I2C (OLED + BME280, AHT10/20, SHT31, BH1750):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>Heltec V4 / V3:</b> <code>SDA = 17</code>, <code>SCL = 18</code>.</li>' +
    '<li><b>ESP32-S3 Mini / C3 SuperMini:</b> <code>SDA = 8</code>, <code>SCL = 9</code> (или любые свободные).</li>' +
    '<li><b>Классический ESP32:</b> <code>SDA = 21</code>, <code>SCL = 22</code>.</li></ul>',
  exti2c: '<b>Внешний дополнительный I2C-датчик (SHT31 / SHT40 / SHT45 / BME280 на проводе 1–15 м):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>Выбор пинов SDA / SCL:</b> можно указать <b>те же 17 / 18</b> (если адреса датчиков не пересекаются: напр. BME280=0x76, SHT31/45=0x44, второй SHT31=0x45), <b>либо любую свободную пару GPIO</b> (например, <code>19 / 20</code>) — прошивка запустит отдельную шину <code>Wire1</code> на пониженной частоте <b>50 кГц</b> специально для длинного кабеля.</li>' +
    '<li><b>Длина кабеля и подтягивающие резисторы к +3.3В (на стороне датчика, витая пара UTP: Пара 1 = <code>SDA + GND</code>, Пара 2 = <code>SCL + 3.3В</code>):</b><br>• <b>До 1.5–2 м:</b> дополнительные резисторы <b>не нужны</b> (хватает штатных <code>10 кОм</code> на плате датчика).<br>• <b>2–5 м:</b> <code>4.7 кОм → 3.3 кОм</code> (2 м = не нужно / 4.7 кОм, 5 м = 3.3 кОм).<br>• <b>5–10 м:</b> <code>3.3 кОм → 2.7 кОм</code> (5 м = 3.3 кОм, 10 м = 2.7 кОм).<br>• <b>10–15 м:</b> <code>2.7 кОм → 2.2 кОм</code> (10 м = 2.7 кОм, 15 м = 2.2 кОм) + конденсатор <b>0.1 мкФ</b> по питанию (<code>3.3В — GND</code>) на стороне датчика.<br><i>Правило: чем длиннее кабель, тем меньше номинал резистора: 10 кОм (до 2 м) → 4.7 кОм (3 м) → 3.3 кОм (5 м) → 2.7 кОм (10 м) → 2.2 кОм (15 м).</i></li>' +
    '<li><b>Алиасы и Авто/БК:</b> задайте каждому датчику имя (<i>Улица, Салон, ДВС, Масло, АКПП, ОЖ, Омывайка</i>) — оно выведется отдельным слайдом на экран, в веб-морду и в эфир LoRa.</li></ul>',
  gps: '<b>Модуль GNSS / GPS (UART 9600 бод):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>Heltec V4:</b> <code>PWR = 34</code>, <code>RX = 42</code>, <code>TX = 41</code>.</li>' +
    '<li><b>V3 / S3 Mini / C3 / ESP32:</b> любые 2 свободных UART-пина; при прямом питании 3.3В ставьте <code>PWR = 0</code>.</li></ul>',
  leds: '<b>1. Привязка индикаторов к морде часов (маскоту / Джарвису):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>LED ИИ (110) и RGB-бар ИИ (R 112 / G 113 / B 114):</b> синхронно повторяют состояния морды часов — синий/голубой пульс при речи и запросах ИИ, зелёный в норме, красный при тревогах, будильнике и перегреве.</li>' +
    '<li><b>LED Заряд (106) / АКБ (107) / Будил (108) / Тайм (109):</b> дублируют молнию, разряд, звонок и таймер на морде часов.</li>' +
    '<li><b>LED LoRa (100):</b> короткая вспышка при приёме/передаче пакетов (на Heltec V4/V3 встроенный белый LED = <code>GPIO 35</code>).</li></ul>' +
    '<b>2. Допустимые пины по платам и расширителям (0 или 255 = выкл):</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>Heltec V4.2 / V4.3 / V3 (ESP32-S3):</b> свободные I/O <code>1..21, 33..48</code> (встр. LED = <code>35</code>; не трогать <code>26..32</code>).</li>' +
    '<li><b>ESP32-S3 WROOM / N16R8 / Mini / SuperMini:</b> <code>1..21, 33..48</code> (резистор 220–470 Ом на каждый LED).</li>' +
    '<li><b>ESP32 Classic WROOM-32 / WROVER:</b> выходы <code>2, 4, 13, 14, 16..19, 21..23, 25..27, 32, 33</code> (<code>34..39</code> только вход!).</li>' +
    '<li><b>ESP32-C3:</b> <code>0..10, 20, 21</code> (встр. LED = <code>8</code>; не трогать <code>11..17</code> Flash).</li>' +
    '<li><b>ESP32-C5 / C6:</b> <code>0..7, 10, 11, 15, 18..23</code> (не трогать <code>24..30</code> Flash).</li>' +
    '<li><b>ESP32-H4 / H2 (BLE / 802.15.4, без Wi-Fi):</b> <code>0..5, 8..14, 22..27</code>.</li>' +
    '<li><b>Расширители I2C (для DIY и плат с малым числом ног):</b> <code>100..131</code> — каналы ШИМ <b>PCA9685</b> (плавная яркость LED и RGB); <code>200..231</code> — выходы <b>MCP23017 / PCF8574</b>.</li></ul>',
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
    '<li><b>5 кликов:</b> погасить экран OLED (Sleep); <b>1 клик</b> при погашенном экране — разбудить на 30 сек.</li>' +
    '<li><b>6 кликов:</b> переключение канала 2.4 ГГц: <code>Wi-Fi -> BLE -> ВЫКЛ</code>.</li>' +
    '<li><b>7 кликов:</b> принудительное обновление погоды и GPS.</li>' +
    '<li><b>8 кликов:</b> инверсия цветов экрана.</li>' +
    '<li><b>9 кликов:</b> быстрый запуск/остановка таймера (5 мин).</li>' +
    '<li><b>10 кликов:</b> переключение карусели <code>Авто (А) <-> Ручной (Р)</code>.</li>' +
    '<li><b>Удержание (≥ 0.8 сек):</b> открыть экранное меню (1 клик — выбор, удержание — подтвердить).</li></ul>',
  wired: '<b>Проводное подключение к роутерам (MikroTik / OpenWrt) и спутниковым терминалам:</b><ul style="margin:6px 0;padding-left:18px;">' +
    '<li><b>1. Аппаратный модуль W5500 Ethernet (RJ45, SPI-1):</b> работает на <b>всех</b> платах (ESP32-S3, C3, Classic). Подключается к свободной шине SPI-1 (Heltec V4: <code>MOSI 45, SCLK 47, CS 48</code>). Обеспечивает 100 Мбит/с без нагрузки на CPU и автоматический переход на резерв при обрыве кабеля.</li>' +
    '<li><b>2. Прямой USB Type-C / OTG (только ESP32-S3):</b> чипы <b>ESP32-S3</b> имеют аппаратный контроллер USB-OTG и могут определяться роутером MikroTik / Linux как USB-сетевая карта (<code>CDC-ECM / NCM</code>). Чипы <b>ESP32-C3</b> и <b>ESP32 Classic</b> аппаратного USB-OTG <b>не имеют</b> — на них через Type-C работает универсальный консольный DTN-шлюз (<code>spool_stat / spool_pull / spool_push</code> на 115200 бод).</li>' +
    '<li><b>3. Внешние адаптеры USB↔RJ45 (RTL8152 / AX88772):</b> требуют режима USB Host + кастомного драйвера lwIP; в полевых условиях рекомендуется использовать <b>W5500 SPI</b> как основной стабильный канал, а USB Type-C — как резервный шлюз.</li></ul>'
};

window.showHelp = function(t){var el=document.getElementById('help_body');el.style.whiteSpace='normal';el.innerHTML=window.helpDb[t]||'';document.getElementById('help_modal').style.display='flex';};

window.showHelp = function(t){var el=document.getElementById('help_body');el.style.whiteSpace='normal';el.innerHTML=window.helpDb[t]||'';document.getElementById('help_modal').style.display='flex';};
function searchPinout(e){const q=encodeURIComponent(document.getElementById('pin_q').value||'ESP32 pinout');const u=(e==='ya')?('https:/'+'/yandex'+'.ru/search/?text='):('https:/'+'/www.google'+'.com/search?q=');window.open(u+q,'_blank');}
function searchPinout(e){const q=encodeURIComponent(document.getElementById('pin_q').value||'ESP32 pinout');const u=(e==='ya')?('https:/'+'/yandex'+'.ru/search/?text='):('https:/'+'/www.google'+'.com/search?q=');window.open(u+q,'_blank');}
function toggleGear(){const g=document.getElementById('gear_box');g.style.display=(g.style.display==='none')?'block':'none';}
function syncMods(saveNow){
  let m=0;document.querySelectorAll('.mod-chk').forEach(c=>{if(c.checked)m|=parseInt(c.dataset.bit);});
  document.querySelectorAll('.tab[data-mod]').forEach(t=>{
    const b=parseInt(t.dataset.mod);
    const show=(m===0)?(b!==128):((m&b)!==0);
    t.style.display=show?'inline-block':'none';
  });
  window.curModMask=m;
  if(saveNow)fetch('/api/mods?m='+m);
}
function applyPreset(v){
  if(!v)return;
  const setVals=obj=>Object.keys(obj).forEach(k=>{const el=document.getElementById(k);if(el){if(el.type==='checkbox')el.checked=!!obj[k];else el.value=obj[k];}});
  const setMask=mask=>{document.querySelectorAll('.mod-chk').forEach(c=>{c.checked=!!(mask&parseInt(c.dataset.bit));});syncMods(false);};
  if(v==='zero'){
    document.querySelectorAll('input[type="number"]').forEach(i=>{if(!['gmtOffsetSec','koboldPort','bridgePort','mqttPort','loraBeaconSec','loraPosSec','loraHopLimit','loraTxPower','alarmHour','alarmMin','nightDimPct','ledNormPct','ledErrPct','ipAutoPollMin'].includes(i.id))i.value=0;});
    setVals({loraBeaconSec:3600,loraPosSec:3600,loraTelMin:30,ipAutoPollEnabled:true,ipAutoPollMin:4,loraEnabled:false,mqttEnabled:false,gpsEnabled:false,internalOledEnabled:false,extDispBus:0,pca9685Enabled:false,mcp23017Enabled:false,extBatEnabled:false});
    setMask(0);
  } else if(v==='v43'||v==='v42'){
    setVals({loraCsPin:8,loraDio1Pin:14,loraRstPin:12,loraBusyPin:13,loraSckPin:9,loraMisoPin:11,loraMosiPin:10,loraFemPwrPin:7,loraFemCsdPin:2,loraFemRxPin:5,loraFemTxPin:(v==='v42'?46:0),loraVextPin:36,sensorSdaPin:17,sensorSclPin:18,extDispBus:2,extDispChip:2,extDispW:240,extDispH:320,extDispSdaMosi:45,extDispSclSclk:47,extDispCs:48,extDispDc:15,extDispRst:16,extDispBl:6,gpsPwrPin:34,gpsRxPin:42,gpsTxPin:41,batAdcPin:1,batDivMult:'4.90',launcherBtnPin:33,ledLoraPin:100,ledMqttPin:101,ledWifiPin:102,ledBlePin:103,ledGpsPin:104,ledUsbPin:105,ledChgPin:106,ledBatPin:107,ledAlarmPin:108,ledTimerPin:109,ledAiPin:110,ledNetPin:111,rgbMode:1,rgbRPin:112,rgbGPin:113,rgbBPin:114,loraEnabled:true,loraTxEnabled:true,mqttEnabled:true,gpsEnabled:true,internalOledEnabled:true,pca9685Enabled:true,mcp23017Enabled:false});
    setMask(63);
  } else if(v==='v3'){
    setVals({loraCsPin:8,loraDio1Pin:14,loraRstPin:12,loraBusyPin:13,loraSckPin:9,loraMisoPin:11,loraMosiPin:10,loraFemPwrPin:0,loraFemCsdPin:0,loraFemRxPin:0,loraFemTxPin:0,loraVextPin:21,sensorSdaPin:17,sensorSclPin:18,batAdcPin:1,batDivMult:'4.90',ledLoraPin:35,loraEnabled:true,loraTxEnabled:true,internalOledEnabled:true,extDispBus:0,pca9685Enabled:false,mcp23017Enabled:false});
    setMask(15);
  } else if(v==='c3'){
    setVals({loraCsPin:7,loraDio1Pin:3,loraRstPin:2,loraBusyPin:10,loraSckPin:4,loraMisoPin:5,loraMosiPin:6,loraFemPwrPin:0,loraFemCsdPin:0,loraFemRxPin:20,loraFemTxPin:0,loraVextPin:0,sensorSdaPin:8,sensorSclPin:9,batAdcPin:0,solarAdcPin:1,sdCsPin:21,ledLoraPin:8,loraEnabled:true,loraTxEnabled:true,internalOledEnabled:false,extDispBus:0,pca9685Enabled:false});
    setMask(7);
  } else if(v==='s3m'){
    setVals({loraCsPin:10,loraDio1Pin:4,loraRstPin:5,loraBusyPin:6,loraSckPin:12,loraMisoPin:13,loraMosiPin:11,loraFemPwrPin:0,loraFemCsdPin:0,loraFemRxPin:0,loraFemTxPin:0,loraVextPin:0,sensorSdaPin:8,sensorSclPin:9,batAdcPin:1,ledLoraPin:48,loraEnabled:true,loraTxEnabled:true,internalOledEnabled:false,extDispBus:0});
    setMask(15);
  } else if(v==='cls'||v==='clse'){
    setVals({loraCsPin:5,loraDio1Pin:26,loraRstPin:14,loraBusyPin:27,loraSckPin:18,loraMisoPin:19,loraMosiPin:23,loraFemPwrPin:0,loraFemCsdPin:0,loraFemRxPin:(v==='clse'?4:0),loraFemTxPin:(v==='clse'?16:0),loraVextPin:0,sensorSdaPin:21,sensorSclPin:22,batAdcPin:35,ledLoraPin:2,loraEnabled:true,loraTxEnabled:true,internalOledEnabled:false,extDispBus:0});
    setMask(15);
  }
}
function liveCrop(){fetch('/api/tft_crop?x='+tftCropX.value+'&y='+tftCropY.value+'&w='+tftCropW.value+'&h='+tftCropH.value+'&z='+tftZoomPct.value);}
function addNodeManual(){
  const id=document.getElementById('man_id').value.trim(),nm=document.getElementById('man_name').value.trim();
  const isIp=/^\d{1,3}(\.\d{1,3}){3}(:\d+)?$/.test(nm)||/^\d{1,3}(\.\d{1,3}){3}(:\d+)?$/.test(id);
  if(isIp){
    if(!nm)document.getElementById('man_name').value=id;
    saveExtSensCfg();pollExtSensorsNow(true);return;
  }
  if(id)fetch('/api/add_node?id='+encodeURIComponent(id)+'&name='+encodeURIComponent(nm)).then(()=>refreshState());
}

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
    if(d.alarmHour>23)d.alarmHour=7;if(d.alarmMin>59)d.alarmMin=30;
    fields.forEach(k=>{const el=document.getElementById(k);if(el&&d[k]!==undefined){if(el.type==='checkbox')el.checked=!!d[k];else if(k==='gmtOffsetSec')el.value=String(Math.round((Number(d[k])/3600)*2)/2);else el.value=String(d[k]);}});
    const m=(d.alarmDaysMask!==undefined)?d.alarmDaysMask:127;
    for(let i=0;i<7;i++){const cb=document.getElementById('ad'+i);if(cb)cb.checked=!!(m&(1<<i));}
    if(d.car){
      Object.keys(d.car).forEach(k=>{const el=document.getElementById('car_'+k);if(el){if(el.type==='checkbox')el.checked=!!d.car[k];else el.value=String(d.car[k]);}});
      for(let i=1;i<=5;i++){if(d.car.scrChip)document.getElementById('car_scrChip_'+i).value=d.car.scrChip[i-1]||0;if(d.car.scrCs)document.getElementById('car_scrCs_'+i).value=d.car.scrCs[i-1]||0;if(d.car.scrRole)document.getElementById('car_scrRole_'+i).value=d.car.scrRole[i-1]||i;}
    }
    if(d.chip){
      const cb=document.getElementById('chip_badge');
      if(cb)cb.innerText='['+d.chip+(d.brd?' | '+d.brd:'')+']';
      if(d.wfHw===0){
        ['wifiSsid','wifiPass','apSsid'].forEach(id=>{const e=document.getElementById(id);if(e){e.style.opacity='0.55';e.title='Встроенный Wi-Fi отсутствует в чипе (требуется внешний модуль)';}});
      }
      if(d.blHw===0){
        const r24=document.getElementById('radio24Mode');
        if(r24&&r24.options[1])r24.options[1].text='1 - BLE (нет в чипе — внешн.)';
      }
    }
    toggleEvMode(document.getElementById('car_powerType')?.value||'0');
    const mm=d.enabledModulesMask||0;window.curModMask=mm;
    document.querySelectorAll('.mod-chk').forEach(c=>{c.checked=!!(mm&parseInt(c.dataset.bit));});
    const prm=(d.proxyRouteMask!==undefined)?d.proxyRouteMask:0;
    document.querySelectorAll('.prx-rt').forEach(c=>{c.checked=!!(prm&parseInt(c.dataset.bit));});
    if(d.radioEx)for(let i=0;i<4;i++){const x=d.radioEx[i];if(x&&document.getElementById('rx_ct_'+i)){document.getElementById('rx_ct_'+i).value=x.ct||0;document.getElementById('rx_tx_'+i).checked=!!x.tx;document.getElementById('rx_ld_'+i).value=x.ld?1:0;document.getElementById('rx_br_'+i).checked=!!x.br;document.getElementById('rx_fq_'+i).value=x.fq||869.075;document.getElementById('rx_fo_'+i).value=x.fo||0;document.getElementById('rx_cn_'+i).value=x.cn||0;document.getElementById('rx_mp_'+i).value=x.mp||0;document.getElementById('rx_cm_'+i).checked=!!x.cm;document.getElementById('rx_bw_'+i).value=x.bw||250;document.getElementById('rx_sf_'+i).value=x.sf||11;document.getElementById('rx_cr_'+i).value=x.cr||5;document.getElementById('rx_pw_'+i).value=x.pw||20;document.getElementById('rx_tc_'+i).value=x.tc||1;document.getElementById('rx_rb_'+i).value=x.rb||2;document.getElementById('rx_rl_'+i).value=x.rl||0;document.getElementById('rx_re_'+i).value=x.re||0;document.getElementById('rx_bc_'+i).value=x.bc||3600;document.getElementById('rx_ps_'+i).value=x.ps||3600;document.getElementById('rx_tm_'+i).value=x.tm||0;document.getElementById('rx_nm_'+i).value=x.nm||'LongFast';document.getElementById('rx_pk_'+i).value=x.pk||'AQ==';document.getElementById('rx_up_'+i).checked=!!x.up;document.getElementById('rx_dn_'+i).checked=!!x.dn;document.getElementById('rx_ok_'+i).checked=!!x.ok;['p1','p2','p3','p4','p5','p6','p7','f1','f2','f3','f4'].forEach(f=>{if(document.getElementById('rx_'+f+'_'+i))document.getElementById('rx_'+f+'_'+i).value=x[f]||0;});}}
    if(d.busSlot)for(let i=0;i<10;i++){const x=d.busSlot[i];if(x&&document.getElementById('bs_dt_'+i)){document.getElementById('bs_dt_'+i).value=x.dt||0;document.getElementById('bs_bt_'+i).value=x.bt||0;document.getElementById('bs_p1_'+i).value=x.p1||0;document.getElementById('bs_p2_'+i).value=x.p2||0;document.getElementById('bs_p3_'+i).value=x.p3||0;document.getElementById('bs_p4_'+i).value=x.p4||0;document.getElementById('bs_bd_'+i).value=x.bd||115200;document.getElementById('bs_en_'+i).checked=!!x.en;document.getElementById('bs_lb_'+i).value=x.lb||'';}}
    if(d.usbHub)for(let i=0;i<8;i++){const x=d.usbHub[i];if(x&&document.getElementById('uh_dt_'+i)){document.getElementById('uh_dt_'+i).value=x.dt||0;document.getElementById('uh_en_'+i).checked=!!x.en;document.getElementById('uh_lb_'+i).value=x.lb||'';}}
    if(d.mqttCh)for(let i=0;i<6;i++){const x=d.mqttCh[i];if(!x)continue;if(document.getElementById('mcenc_'+i))document.getElementById('mcenc_'+i).checked=(x.enc!==undefined?!!x.enc:true);if(document.getElementById('mcjsn_'+i))document.getElementById('mcjsn_'+i).checked=!!x.jsn;if(document.getElementById('mctls_'+i))document.getElementById('mctls_'+i).checked=!!x.tls;if(document.getElementById('mcpxc_'+i))document.getElementById('mcpxc_'+i).checked=(x.pxc!==undefined?!!x.pxc:true);if(i>=3&&document.getElementById('mcen_'+i)){document.getElementById('mcen_'+i).checked=!!x.en;document.getElementById('mcbr_'+i).checked=!!x.br;document.getElementById('mcpx_'+i).checked=!!x.px;document.getElementById('mcsv_'+i).value=x.sv||'';document.getElementById('mcpt_'+i).value=x.pt||1883;document.getElementById('mcus_'+i).value=x.us||'meshdev';document.getElementById('mcpw_'+i).value=x.pw||'large4cats';document.getElementById('mctp_'+i).value=x.tp||'msh/RU/#';}}
    if(d.ledPin2)for(let i=0;i<14;i++){if(document.getElementById('ld2_'+i))document.getElementById('ld2_'+i).value=d.ledPin2[i]||0;if(document.getElementById('ldp_'+i))document.getElementById('ldp_'+i).value=d.ledPol[i]||0;}
    if(d.extSens)for(let i=0;i<4;i++){const x=d.extSens[i];if(document.getElementById('esm_'+i)){document.getElementById('esm_'+i).value=x.m||0;document.getElementById('esa_'+i).value=x.a||'';document.getElementById('esz_'+i).value=x.z||2;document.getElementById('ess_'+i).checked=!!x.s;document.getElementById('esl_'+i).checked=!!x.l;}}
    if(d.analogShape!==undefined)window.detState.analog={skin:d.analogSkin||0,shape:d.analogShape,bpos:d.analogBoxPos,sec:d.analogSecHand,top:d.analogTopFmt,bot:d.analogBotFmt,lft:d.analogLeftFmt,rgt:d.analogRightFmt};
    if(d.radarScaleM!==undefined)window.detState.radar={sc:d.radarScaleM,flt:d.radarFilter,mbg:d.radarMapBg||0};
    if(d.mapCropShape!==undefined)window.detState.map={shp:d.mapCropShape};
    if(!d.wifiSsid&&!d.loraEnabled){
      fetch('/api/cfg_backup',{cache:'no-store'}).then(r=>r.json()).then(bk=>{
        if(bk&&Object.keys(bk).length>2){
          fields.forEach(k=>{
            const el=document.getElementById(k);
            if(el&&bk[k]!==undefined){
              const bkV=(k==='gmtOffsetSec')?String(Math.round((Number(bk[k])/3600)*2)/2):String(bk[k]);
              if(el.type==='checkbox')el.checked=(bk[k]==='1'||bk[k]===true);
              else el.value=bkV;
            }
          });
          updBrightLabels();updBandBtnLabels();
        }
      }).catch(()=>{});
    }

    if(document.getElementById('launcherBtnPin_r')&&document.getElementById('launcherBtnPin'))document.getElementById('launcherBtnPin_r').value=document.getElementById('launcherBtnPin').value;
    rebuildRelaysTable();syncMods();updBrightLabels();updBandBtnLabels();window.cfgLoaded=true;
  });
}

function updBrightLabels(){
  const bi=document.getElementById('internalOledBrightness'),be=document.getElementById('extDispBrightness'),ln=document.getElementById('ledNormPct'),le=document.getElementById('ledErrPct'),nt=document.getElementById('nightDimPct');
  if(bi){const t=`Яркость OLED (${bi.value} / ${Math.round(bi.value*100/255)}%)`;document.getElementById('lbl_br_int').innerText=t;bi.title=t;}
  if(be){const t=`Яркость внешнего экрана (${be.value} / ${Math.round(be.value*100/255)}%)`;document.getElementById('lbl_br_ext').innerText=t;be.title=t;}
  if(ln&&le){const t=`Яркость LED (Норма ${ln.value}% / Ошибка ${le.value}%)`;document.getElementById('lbl_br_led').innerText=t;ln.title='Норма: '+ln.value+'%';le.title='Ошибка: '+le.value+'%';}
  if(nt){const t=`Ночная яркость экранов и LED (${nt.value}%, с 23:00 до 06:00)`;document.getElementById('lbl_br_nt').innerText=t;nt.title=t;}
}
function saveAll(noReboot){
  if(!window.cfgLoaded){alert('Конфиг ещё не загружен с платы, сохранение заблокировано!');return;}
  const o={};
  fields.forEach(k=>{const el=document.getElementById(k);if(el){if(k==='gmtOffsetSec')o[k]=String(Math.round((parseFloat(String(el.value).replace(',','.'))||0)*3600));else o[k]=el.type==='checkbox'?(el.checked?'1':'0'):String(el.value);}});
  let m=0;for(let i=0;i<7;i++){const cb=document.getElementById('ad'+i);if(cb&&cb.checked)m|=(1<<i);}
  o.alarmDaysMask=String(m);
  o.enabledModulesMask=String(window.curModMask||0);
  let prm=0;document.querySelectorAll('.prx-rt').forEach(c=>{if(c.checked)prm|=parseInt(c.dataset.bit);});
  o.proxyRouteMask=String(prm);
  for(let i=0;i<4;i++){
    if(document.getElementById('rx_ct_'+i)){
      ['ct','fq','fo','cn','mp','bw','sf','cr','pw','tc','rb','rl','re','bc','ps','tm','nm','pk','p1','p2','p3','p4','p5','p6','p7','f1','f2','f3','f4'].forEach(f=>{const el=document.getElementById('rx_'+f+'_'+i);if(el)o['rx_'+f+'_'+i]=String(el.value);});
      o['rx_ld_'+i]=String(document.getElementById('rx_ld_'+i).value);
      ['tx','br','cm','up','dn','ok'].forEach(f=>{const el=document.getElementById('rx_'+f+'_'+i);if(el)o['rx_'+f+'_'+i]=el.checked?'1':'0';});
    }
  }
  for(let i=0;i<10;i++){
    if(document.getElementById('bs_dt_'+i)){o['bs_dt_'+i]=String(document.getElementById('bs_dt_'+i).value);o['bs_bt_'+i]=String(document.getElementById('bs_bt_'+i).value);o['bs_p1_'+i]=String(document.getElementById('bs_p1_'+i).value);o['bs_p2_'+i]=String(document.getElementById('bs_p2_'+i).value);o['bs_p3_'+i]=String(document.getElementById('bs_p3_'+i).value);o['bs_p4_'+i]=String(document.getElementById('bs_p4_'+i).value);o['bs_bd_'+i]=String(document.getElementById('bs_bd_'+i).value);o['bs_en_'+i]=document.getElementById('bs_en_'+i).checked?'1':'0';o['bs_lb_'+i]=String(document.getElementById('bs_lb_'+i).value);}
  }
  for(let i=0;i<8;i++){
    if(document.getElementById('uh_dt_'+i)){o['uh_dt_'+i]=String(document.getElementById('uh_dt_'+i).value);o['uh_en_'+i]=document.getElementById('uh_en_'+i).checked?'1':'0';o['uh_lb_'+i]=String(document.getElementById('uh_lb_'+i).value);}
  }
  for(let i=0;i<6;i++){
    if(document.getElementById('mcenc_'+i))o['mcenc_'+i]=document.getElementById('mcenc_'+i).checked?'1':'0';
    if(document.getElementById('mcjsn_'+i))o['mcjsn_'+i]=document.getElementById('mcjsn_'+i).checked?'1':'0';
    if(document.getElementById('mctls_'+i))o['mctls_'+i]=document.getElementById('mctls_'+i).checked?'1':'0';
    if(document.getElementById('mcpxc_'+i))o['mcpxc_'+i]=document.getElementById('mcpxc_'+i).checked?'1':'0';
    if(i>=3&&document.getElementById('mcen_'+i)){o['mcen_'+i]=document.getElementById('mcen_'+i).checked?'1':'0';o['mcbr_'+i]=document.getElementById('mcbr_'+i).checked?'1':'0';o['mcpx_'+i]=document.getElementById('mcpx_'+i).checked?'1':'0';o['mcsv_'+i]=String(document.getElementById('mcsv_'+i).value);o['mcpt_'+i]=String(document.getElementById('mcpt_'+i).value);o['mcus_'+i]=String(document.getElementById('mcus_'+i).value);o['mcpw_'+i]=String(document.getElementById('mcpw_'+i).value);o['mctp_'+i]=String(document.getElementById('mctp_'+i).value);}
  }

  const da=window.detState.analog,dr=window.detState.radar,dm=window.detState.map;
  o.analogSkin=String(da.skin||0);
  o.analogShape=String(da.shape);
  o.analogBoxPos=String(da.bpos);
  o.analogSecHand=String(da.sec);
  o.analogTopFmt=String(da.top);
  o.analogBotFmt=String(da.bot);
  o.analogLeftFmt=String(da.lft);
  o.analogRightFmt=String(da.rgt);
  o.radarScaleM=String(dr.sc);
  o.radarFilter=String(dr.flt);
  o.radarMapBg=String(dr.mbg);
  o.mapCropShape=String(dm.shp);
  document.querySelectorAll('[id^="car_"]').forEach(el=>{if(el.id!=='car_cards_box')o[el.id]=el.type==='checkbox'?(el.checked?'1':'0'):String(el.value);});
  for(let i=0;i<8;i++){
    const cp=document.getElementById('ch_p_'+i),cn=document.getElementById('ch_n_'+i),cm=document.getElementById('ch_m_'+i),ci=document.getElementById('ch_i_'+i);
    if(cp)o['rl_p'+i]=String(cp.value);if(cn)o['rl_n'+i]=String(cn.value);if(cm)o['rl_m'+i]=String(cm.value);if(ci)o['rl_i'+i]=ci.checked?'1':'0';
  }
  for(let i=0;i<14;i++){const p2=document.getElementById('ld2_'+i),pl=document.getElementById('ldp_'+i);if(p2)o['ld2_'+i]=String(p2.value);if(pl)o['ldp_'+i]=String(pl.value);}
  for(let i=0;i<4;i++){const m=document.getElementById('esm_'+i);if(m){o['esm_'+i]=String(m.value);o['esa_'+i]=String(document.getElementById('esa_'+i).value);o['esz_'+i]=String(document.getElementById('esz_'+i).value);o['ess_'+i]=document.getElementById('ess_'+i).checked?'1':'0';o['esl_'+i]=document.getElementById('esl_'+i).checked?'1':'0';}}
  if(noReboot)o.noreboot='1';
  const btn=document.getElementById('btn_apply_live');
  if(noReboot&&btn)btn.innerText='⏳ Применяю...';
  fetch('/api/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)}).then(r=>{
    if(r.ok){
      if(!noReboot){
        const rb=document.getElementById('btn_save_reb');
        let sec=15;
        if(rb){rb.style.background='#dc2626';rb.disabled=true;rb.innerText='🔄 Ребут: '+sec+'с...';}
        const iv=setInterval(()=>{
          sec--;
          if(sec>0){if(rb)rb.innerText='🔄 Ребут: '+sec+'с...';}
          else{clearInterval(iv);location.reload();}
        },1000);
      }
      else{loadCfg();refreshState();if(btn){btn.innerText='✔ Применено';setTimeout(()=>btn.innerText='⚡ Применить',1500);}}
    }else{if(btn)btn.innerText='⚡ Применить';alert('Ошибка сохранения: '+r.status);}

  });
}

window.detState={analog:{skin:0,shape:0,bpos:1,sec:1,top:0,bot:0,lft:2,rgt:3},radar:{sc:1000,flt:0,mbg:0},map:{shp:0},wList:[{pr:0,ct:'Москва',ak:'',lat:55.7558,lon:37.6173,gps:0,scr:1}]};

function renderWeatherSlotsUi(){
  const box=document.getElementById('dm_w_list');if(!box)return;
  box.innerHTML=window.detState.wList.map((w,i)=>`<div style="display:flex;gap:8px;align-items:stretch;background:#0f172a;border:1px solid ${w.scr?'#38bdf8':'#334155'};border-radius:6px;padding:7px;margin-bottom:6px;flex-wrap:wrap;">
    <div style="flex-shrink:0;">
      <div style="font-size:10.5px;color:#94a3b8;margin-bottom:2px;">Слайд #${i+1} (OLED):</div>
      <canvas id="w_prev_cv_${i}" width="128" height="64" style="background:#000;border:1px solid ${w.scr?'#38bdf8':'#475569'};border-radius:4px;display:block;"></canvas>
    </div>
    <div style="flex:1;min-width:230px;">
      <div style="display:flex;gap:4px;align-items:center;margin-bottom:4px;">
        <b style="color:#7dd3fc;">#${i+1}</b>
      <select style="flex:1;margin:0;padding:4px;" onchange="window.detState.wList[${i}].pr=parseInt(this.value);renderWeatherSlotsUi();markWeatherDirty(true);">
        <option value="0" ${w.pr==0?'selected':''}>Open-Meteo (Без ключа)</option>
        <option value="3" ${w.pr==3?'selected':''}>MET Norway / Yr.no (Без ключа)</option>
        <option value="7" ${w.pr==7?'selected':''}>MSN Weather (Без ключа)</option>
        <option value="2" ${w.pr==2?'selected':''}>WeatherAPI (Ключ)</option>
        <option value="5" ${w.pr==5?'selected':''}>OpenWeatherMap (Ключ)</option>
        <option value="1" ${w.pr==1?'selected':''}>Яндекс.Погода (Ключ)</option>
        <option value="4" ${w.pr==4?'selected':''}>Gismeteo (Токен)</option>
        <option value="6" ${w.pr==6?'selected':''}>Свой URL / JSON</option>
      </select>
      ${window.detState.wList.length>1?`<button type="button" class="warn" style="margin:0;padding:3px 7px;" onclick="window.detState.wList.splice(${i},1);renderWeatherSlotsUi();markWeatherDirty(true);">🗑</button>`:''}
    </div>
    ${w.pr>0&&w.pr!=3&&w.pr!=7?`<input type="text" value="${w.ak||''}" placeholder="${w.pr==6?'URL с {lat}, {lon}, {city}':'API-ключ / Токен провайдера'}" style="margin:0 0 4px 0;padding:4px;" oninput="markWeatherDirty(true)" onchange="window.detState.wList[${i}].ak=this.value;">`:''}
    <div style="display:flex;gap:4px;margin-bottom:4px;">
      <input type="text" value="${w.ct||''}" placeholder="${(w.pr==2||w.pr==3||w.pr==5)?'Город (Латиница/Кириллица -> транслит)':'Город (напр. Златоуст)'}" style="flex:1;margin:0;padding:4px;" oninput="this.value=this.value.replace(/[^a-zA-Zа-яА-ЯёЁ0-9\\s\\-]/g,'');markWeatherDirty(true)" onchange="window.detState.wList[${i}].ct=this.value;drawWeatherPreviewModal();">
      <button type="button" class="sec" style="margin:0;padding:4px 8px;" onclick="geoLookupCity(${i});markWeatherDirty(true);" title="Найти координаты города">🔍</button>
    </div>
    <div style="display:flex;gap:4px;align-items:center;flex-wrap:wrap;">
      <input type="text" id="w_lat_${i}" value="${w.lat}" ${w.gps?'disabled':''} style="width:82px;margin:0;padding:4px;" oninput="markWeatherDirty(true)" onchange="window.detState.wList[${i}].lat=parseFloat(String(this.value).replace(',','.'))||0;">
      <input type="text" id="w_lon_${i}" value="${w.lon}" ${w.gps?'disabled':''} style="width:82px;margin:0;padding:4px;" oninput="markWeatherDirty(true)" onchange="window.detState.wList[${i}].lon=parseFloat(String(this.value).replace(',','.'))||0;">
      <label class="chk" style="margin:0;font-size:11.5px;"><input type="checkbox" ${w.gps?'checked':''} onchange="window.detState.wList[${i}].gps=this.checked?1:0;renderWeatherSlotsUi();markWeatherDirty(true);"> С GPS</label>
      <label class="chk" style="margin:0;font-size:11.5px;" title="Гнать этот источник погоды через Прокси"><input type="checkbox" ${w.prx?'checked':''} onchange="window.detState.wList[${i}].prx=this.checked?1:0;renderWeatherSlotsUi();markWeatherDirty(true);"> Прокси</label>
      <label class="chk" style="margin:0 0 0 auto;font-size:11.5px;"><input type="checkbox" ${w.scr?'checked':''} onchange="window.detState.wList[${i}].scr=this.checked?1:0;renderWeatherSlotsUi();markWeatherDirty(true);"> В слайд</label>
    </div>
    </div>
  </div>`).join('');
  drawWeatherPreviewModal();
}
function markWeatherDirty(d){
  const b=document.getElementById('btn_w_test');if(!b)return;
  b.disabled=!d;b.className=d?'warn':'sec';b.innerText=d?'⚡ Применить / Тест':'✔ Применено';
}
async function testWeatherSlotsNow(){
  const b=document.getElementById('btn_w_test');if(b){b.disabled=true;b.innerText='⏳ Опрос...';}
  const ac=new AbortController(),tm=setTimeout(()=>ac.abort(),9000);
  try{
    await fetch('/api/weather_src',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(window.detState.wList),signal:ac.signal});
    const r=await fetch('/api/weather_src');const a=await r.json();if(Array.isArray(a)&&a.length)window.detState.wList=a;
  }catch(e){}
  clearTimeout(tm);
  renderWeatherSlotsUi();markWeatherDirty(false);refreshState();
}

function drawWeatherPreviewModal(){
  const dirs=['С','СВ','В','ЮВ','Ю','ЮЗ','З','СЗ'];
  window.detState.wList.forEach((w,i)=>{
    const cv=document.getElementById('w_prev_cv_'+i);if(!cv)return;
    const g=cv.getContext('2d');g.fillStyle='#000';g.fillRect(0,0,128,64);
    const prNames=['Open-Meteo','Яндекс','WeatherAPI','MET Norway','Gismeteo','OpenWeather','Custom','MSN'];
    const pLbl=prNames[w.pr||0]||'Open-Meteo';
    g.fillStyle='#fff';g.font='9px monospace';
    g.fillText(((w.gps?'GPS':(w.ct||'Москва'))+' '+pLbl).slice(0,21),2,11);
    g.font='bold 18px monospace';
    const tTxt=(w.t!==undefined&&w.t!==null)?((w.t>0?'+':'')+Number(w.t).toFixed(1)+'°'):'--.-';
    g.fillText(tTxt,2,36);
    const wc=w.wc??-1;
    g.strokeStyle='#fff';g.lineWidth=1.2;
    if(wc===0){g.beginPath();g.arc(98,22,6,0,6.28);g.stroke();}
    else if(wc>=1&&wc<=3){g.beginPath();g.arc(93,24,5,0,6.28);g.arc(100,23,6,0,6.28);g.stroke();}
    else if((wc>=51&&wc<=67)||(wc>=80&&wc<=82)){g.beginPath();g.arc(96,20,6,0,6.28);g.moveTo(92,28);g.lineTo(90,33);g.moveTo(98,28);g.lineTo(96,33);g.stroke();}
    else if((wc>=71&&wc<=77)||(wc>=85&&wc<=86)){g.beginPath();g.moveTo(96,15);g.lineTo(96,29);g.moveTo(89,22);g.lineTo(103,22);g.moveTo(91,17);g.lineTo(101,27);g.moveTo(101,17);g.lineTo(91,27);g.stroke();}
    else{g.beginPath();g.arc(98,22,6,0,6.28);g.stroke();}
    const hTxt=(w.h!==undefined&&w.h!==null)?(Math.round(w.h)+'%'):'--';
    const pTxt=(w.p!==undefined&&w.p!==null)?(Math.round(w.p)+'мм'):'---';
    const dTxt=(w.wd!==undefined&&w.wd>=0)?dirs[Math.floor((((w.wd+180)%360)+22)%360/45)]:'';
    const wTxt=(w.ws!==undefined&&w.ws!==null)?(dTxt+Number(w.ws).toFixed(0)+'м/с'):'';
    g.font='9px monospace';
    g.fillText(`H:${hTxt} ${pTxt} ${wTxt}`,2,57);
  });
}

async function geoLookupCity(idx){
  const ct=(window.detState.wList[idx]?.ct||'').trim();if(!ct)return;
  try{
    const h='geocoding-api.'+'open-meteo.com';
    const u='https://'+h+'/v1/search?name='+encodeURIComponent(ct)+'&count=1&language=ru';
    const r=await fetch(u);
    const j=await r.json();
    if(j.results&&j.results[0]){window.detState.wList[idx].lat=Number(j.results[0].latitude.toFixed(4));window.detState.wList[idx].lon=Number(j.results[0].longitude.toFixed(4));window.detState.wList[idx].gps=0;renderWeatherSlotsUi();}
  }catch(e){}
}
function drawRadarPreviewModal(){
  const cvT=document.getElementById('rad_prev_tft'),cvO=document.getElementById('rad_prev_oled');if(!cvT||!cvO)return;
  const useBg=document.getElementById('dm_rad_mbg')?.checked;
  const gT=cvT.getContext('2d'),gO=cvO.getContext('2d');
  gT.fillStyle='#020617';gT.fillRect(0,0,96,96);
  if(useBg&&document.getElementById('map_prev_cv')){gT.globalAlpha=0.55;gT.drawImage(document.getElementById('map_prev_cv'),0,0,96,96);gT.globalAlpha=1;}
  gO.fillStyle='#000';gO.fillRect(0,0,96,48);
  gT.strokeStyle='#38bdf8';gT.beginPath();gT.arc(48,48,42,0,6.28);gT.arc(48,48,21,0,6.28);gT.stroke();
  gO.strokeStyle='#fff';gO.beginPath();gO.arc(48,24,21,0,6.28);gO.arc(48,24,10,0,6.28);gO.stroke();
  gT.fillStyle='#4ade80';gT.fillRect(62,30,4,4);gO.fillStyle='#fff';gO.fillRect(62,15,3,3);
}
async function openDetModal(kind){
  window.curDetKind=kind;
  const t=document.getElementById('dm_title'),b=document.getElementById('dm_body');
  if(kind==='weather'){
    t.innerText='Сетевая погода (до 10 источников)';
    b.innerHTML=`<div id="dm_w_list"></div><div style="display:flex;gap:6px;margin-top:4px;">`+
      (window.detState.wList.length<10?`<button type="button" class="ok" style="margin:0;flex:1;" onclick="if(window.detState.wList.length<10){window.detState.wList.push({pr:0,ct:'Москва',ak:'',lat:55.7558,lon:37.6173,gps:0,scr:1});renderWeatherSlotsUi();markWeatherDirty(true);}">➕ Добавить источник</button>`:'')+
      `<button type="button" id="btn_w_test" class="sec" disabled style="margin:0;flex:1;" onclick="testWeatherSlotsNow()">✔ Актуально</button></div>`;
    renderWeatherSlotsUi();
    fetch('/api/weather_src').then(r=>r.json()).then(a=>{if(Array.isArray(a)&&a.length){window.detState.wList=a;renderWeatherSlotsUi();}}).catch(()=>{});
  }else if(kind==='analog'){
    t.innerText='Настройка аналоговых часов и циферблатов';
    const d=window.detState.analog;
    const opts=(p)=>`<option value="0">${p}:Выкл</option><option value="1">${p}:ДД.ММ.ГГ|ДН</option><option value="2">${p}:МММ'ГГ</option><option value="3">${p}:ДД|ДН</option><option value="4">${p}:ДН|ДД</option><option value="5">${p}:МММ</option><option value="6">${p}:ГГГГ</option><option value="7">${p}:ДД</option><option value="8">${p}:ДН</option><option value="9">${p}:Погода (T°)</option><option value="10">${p}:Дом/Сеть T°</option><option value="11">${p}:АКБ %</option>`;
    b.innerHTML=`<div style="margin-bottom:6px;">
      <label style="margin:0 0 3px 0;color:#7dd3fc;">Скин циферблата (только для цветных TFT, OLED до 1" всегда 1-бит классика):</label>
      <select id="dm_a_skin" onchange="document.getElementById('dm_bg_row').style.display=(this.value=='4')?'flex':'none';">
        <option value="0">0 — Классический</option>
        <option value="1">1 — Дайвер Синий (Безель 15/30/45 + 12/6/9)</option>
        <option value="2">2 — Тактический (Суб-шкалы Погода / АКБ)</option>
        <option value="3">3 — Дуговой (Крупные цифры + ГГГГ.МММ.ДД.ДН)</option>
        <option value="4">4 — Своя картинка / фон (TFT)</option>
      </select>
    </div>
    <div id="dm_bg_row" style="display:${d.skin==4?'flex':'none'};gap:6px;align-items:center;margin-bottom:6px;background:#0f172a;padding:6px;border-radius:5px;border:1px solid #334155;">
      <input type="file" id="dm_bg_file" accept="image/*" style="flex:1;margin:0;padding:3px;" onchange="uploadDialBgImage(this)">
      <span id="dm_bg_st" style="font-size:11px;color:#4ade80;">JPG/PNG → TFT</span>
    </div>
    <div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:6px;margin-bottom:6px;">
      <select id="dm_a_shp"><option value="0">Круглый</option><option value="1">Квадратный</option></select>
      <select id="dm_a_bpos"><option value="0">Внутри круга</option><option value="1">Снаружи (бока)</option></select>
      <label class="chk" style="margin:0;"><input type="checkbox" id="dm_a_sec"> Секундная (TFT)</label>
    </div><div style="display:grid;grid-template-columns:1fr 1fr;gap:6px;">
      <select id="dm_a_top">${opts('Верх')}</select><select id="dm_a_bot">${opts('Низ')}</select>
      <select id="dm_a_lft">${opts('Лево')}</select><select id="dm_a_rgt">${opts('Право')}</select>
    </div>`;
    setTimeout(()=>{dm_a_skin.value=d.skin||0;dm_a_shp.value=d.shape;dm_a_bpos.value=d.bpos;dm_a_sec.checked=!!d.sec;dm_a_top.value=d.top;dm_a_bot.value=d.bot;dm_a_lft.value=d.lft;dm_a_rgt.value=d.rgt;},10);
  }else if(kind==='map'){
    t.innerText='Карта местности для экрана';
    b.innerHTML=`<div style="display:flex;gap:8px;align-items:center;flex-wrap:wrap;">
      <button type="button" class="ok" style="margin:0;" onclick="window.returnToMapDet=true;document.getElementById('detModal').style.display='none';openGeoMap(true);">Захватить область на карте</button>
      <select id="dm_m_shp" style="width:110px;margin:0;" onchange="window.detState.map.shp=parseInt(this.value);window.mapTileCache.u='';drawLiveMapPreview(window.lastState);"><option value="0">▭ 2:1 (OLED)</option><option value="1">□ 1:1 (TFT)</option></select>
    </div><div style="display:flex;gap:10px;margin-top:8px;align-items:center;">
      <div><div style="font-size:11px;color:#94a3b8;">TFT (цвет):</div><canvas id="map_prev_cv" width="96" height="48" style="background:#020617;border:1px solid #38bdf8;border-radius:4px;"></canvas></div>
      <div><div style="font-size:11px;color:#94a3b8;">OLED (1-бит):</div><canvas id="map_prev_mono" width="96" height="48" style="background:#020617;border:1px solid #94a3b8;border-radius:4px;"></canvas></div>
    </div>`;
    setTimeout(()=>{dm_m_shp.value=window.detState.map.shp;drawLiveMapPreview(window.lastState);},10);
  }else if(kind==='radar'){
    t.innerText='Настройка слайда Радара';
    const d=window.detState.radar;
    b.innerHTML=`<div style="display:flex;gap:6px;margin-bottom:6px;">
      <select id="dm_rad_sc"><option value="100">Масштаб: 100 м</option><option value="500">Масштаб: 500 м</option><option value="1000">Масштаб: 1 км</option><option value="5000">Масштаб: 5 км</option><option value="15000">Масштаб: 15 км</option></select>
      <select id="dm_rad_flt"><option value="0">Все узлы</option><option value="1">Только LoRa</option><option value="2">Только GPS</option></select>
    </div><label class="chk" style="margin:0 0 8px 0;"><input type="checkbox" id="dm_rad_mbg" onchange="drawRadarPreviewModal()"> Подложка карты на бэкграунде (только TFT)</label>
    <div style="display:flex;gap:12px;align-items:center;">
      <div><div style="font-size:11px;color:#94a3b8;">Превью TFT:</div><canvas id="rad_prev_tft" width="96" height="96" style="background:#020617;border:1px solid #38bdf8;border-radius:4px;"></canvas></div>
      <div><div style="font-size:11px;color:#94a3b8;">Превью OLED:</div><canvas id="rad_prev_oled" width="96" height="48" style="background:#000;border:1px solid #94a3b8;border-radius:4px;"></canvas></div>
    </div>`;
    setTimeout(()=>{dm_rad_sc.value=d.sc;dm_rad_flt.value=d.flt;dm_rad_mbg.checked=!!d.mbg;drawRadarPreviewModal();},10);
  }
  document.getElementById('detModal').style.display='flex';
}
async function applyDetModal(){
  const k=window.curDetKind;
  if(k==='weather'){
    for(let i=0;i<window.detState.wList.length;i++){const w=window.detState.wList[i];if(!w.gps&&w.ct&&Math.abs(w.lat-55.7558)<0.001&&w.ct.toLowerCase()!=='москва')await geoLookupCity(i);}
    await fetch('/api/weather_src',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(window.detState.wList)});
    document.getElementById('detModal').style.display='none';
    refreshState();
    return;
  }else if(k==='analog'){
    window.detState.analog={skin:parseInt(dm_a_skin.value)||0,shape:parseInt(dm_a_shp.value),bpos:parseInt(dm_a_bpos.value),sec:dm_a_sec.checked?1:0,top:parseInt(dm_a_top.value),bot:parseInt(dm_a_bot.value),lft:parseInt(dm_a_lft.value),rgt:parseInt(dm_a_rgt.value)};
  }else if(k==='radar'){
    window.detState.radar={sc:parseInt(dm_rad_sc.value),flt:parseInt(dm_rad_flt.value),mbg:dm_rad_mbg.checked?1:0};
  }
  document.getElementById('detModal').style.display='none';
  saveAll(true);
}

function resetDetModal(){
  const k=window.curDetKind;
  if(k==='weather'){
    window.detState.wList=[{pr:0,ct:'Москва',ak:'',lat:55.7558,lon:37.6173,gps:0,scr:1}];
    renderWeatherSlotsUi();
  }else if(k==='analog'){
    window.detState.analog={skin:0,shape:0,bpos:1,sec:1,top:0,bot:0,lft:2,rgt:3};
    openDetModal('analog');
  }else if(k==='map'){
    window.detState.map={shp:0};
    openDetModal('map');
  }else if(k==='radar'){
    window.detState.radar={sc:1000,flt:0,mbg:0};
    openDetModal('radar');
  }
}
function uploadDialBgImage(inp){
  const f=inp.files[0];if(!f)return;
  const st=document.getElementById('dm_bg_st');if(st)st.innerText='⏳ Сжатие...';
  const img=new Image();
  img.onload=()=>{
    const c=document.createElement('canvas');c.width=120;c.height=96;
    const g=c.getContext('2d');g.drawImage(img,0,0,120,96);
    const d=g.getImageData(0,0,120,96).data;let hx='';
    for(let i=0;i<120*96;i++){const b=(d[i*4]&0xE0)|((d[i*4+1]>>3)&0x1C)|(d[i*4+2]>>6);hx+=b.toString(16).padStart(2,'0');}
    fetch('/api/dial_bg',{method:'POST',headers:{'Content-Type':'text/plain'},body:hx}).then(()=>{if(st)st.innerText='✔ Загружено';});
  };
  img.src=URL.createObjectURL(f);
}

function openAdcQuick(kind){
  window.curAdcKind=kind;
  const b=document.getElementById('aq_body'),t=document.getElementById('aq_title');
  if(kind==='bat'){
    t.innerText='АЦП Внутренней АКБ (107)';
    b.innerHTML=`<label>Пин АЦП внутренней АКБ (Heltec V4/V3 = 1):</label><input type="number" id="aq_p" value="${document.getElementById('batAdcPin').value}">
    <label>Коэф. делителя напряжения (V4 = 4.90, 12В = 5.70):</label><input type="number" step="0.01" id="aq_m" value="${document.getElementById('batDivMult').value}">`;
  }else if(kind==='ext'){
    t.innerText='АЦП Внешней АКБ (115)';
    b.innerHTML=`<label class="chk"><input type="checkbox" id="aq_en" ${document.getElementById('extBatEnabled').checked?'checked':''}> Включить контроль внешней АКБ</label>
    <label>Пин АЦП внешней АКБ (напр. 2 или 3):</label><input type="number" id="aq_p" value="${document.getElementById('extBatAdcPin').value}">
    <label>Коэф. делителя (47кОм/10кОм = 5.70):</label><input type="number" step="0.01" id="aq_m" value="${document.getElementById('extBatDivMult').value}">`;
  }else{
    t.innerText='Солнечная панель / Датчик Люкс (116)';
    b.innerHTML=`<label>Режим использования входа Solar:</label><select id="aq_sm"><option value="0">Зарядка от солнечной панели</option><option value="1">Датчик освещённости (Люкс)</option></select>
    <label>Пин АЦП Solar (0 = выкл):</label><input type="number" id="aq_p" value="${document.getElementById('solarAdcPin').value}">
    <label>Макс. напряжение панели (В, для режима зарядки):</label><input type="number" step="0.1" id="aq_v" value="${document.getElementById('solarMaxV').value}">
    <label>Поправка Люкс/Вольт (для режима освещённости, по умолч. 200):</label><input type="number" step="1" id="aq_lx" value="${document.getElementById('solarLuxMult')?.value||200}">`;
    setTimeout(()=>{if(document.getElementById('aq_sm'))document.getElementById('aq_sm').value=document.getElementById('solarMode')?.value||'0';},10);
  }
  document.getElementById('adcQuickModal').style.display='flex';
}
function applyAdcQuick(){
  const k=window.curAdcKind;
  if(k==='bat'){document.getElementById('batAdcPin').value=document.getElementById('aq_p').value;document.getElementById('batDivMult').value=document.getElementById('aq_m').value;}
  else if(k==='ext'){document.getElementById('extBatEnabled').checked=document.getElementById('aq_en').checked;document.getElementById('extBatAdcPin').value=document.getElementById('aq_p').value;document.getElementById('extBatDivMult').value=document.getElementById('aq_m').value;}
  else{if(!document.getElementById('solarMode')){const h=document.createElement('input');h.type='hidden';h.id='solarMode';document.body.appendChild(h);const h2=document.createElement('input');h2.type='hidden';h2.id='solarLuxMult';document.body.appendChild(h2);}
    document.getElementById('solarMode').value=document.getElementById('aq_sm').value;document.getElementById('solarAdcPin').value=document.getElementById('aq_p').value;document.getElementById('solarMaxV').value=document.getElementById('aq_v').value;document.getElementById('solarLuxMult').value=document.getElementById('aq_lx').value;}
  document.getElementById('adcQuickModal').style.display='none';
  saveAll(true);
}
function setBrightLive(){updBrightLabels();fetch('/api/brightness?int='+internalOledBrightness.value+'&ext='+extDispBrightness.value+'&ln='+ledNormPct.value+'&le='+ledErrPct.value+'&nd='+nightDimPct.value);}
function apiCmd(u){fetch(u).then(()=>refreshState());}
function getPhoneGeo(){navigator.geolocation.getCurrentPosition(p=>{document.getElementById('fixedLat').value=p.coords.latitude.toFixed(8);document.getElementById('fixedLon').value=p.coords.longitude.toFixed(8);document.getElementById('coordSource').value='2';});}
function updChatRemChars(){
  const inp=document.getElementById('chat_in'),lbl=document.getElementById('chat_rem_lbl'),btn=document.getElementById('btn_send_air');
  if(!inp||!lbl)return;
  const txt=inp.value;
  const usedBytes=new TextEncoder().encode(txt).length;
  const remBytes=195-usedBytes;
  const hasCyr=/[^\x00-\x7F]/.test(txt);
  const remChars=remBytes>=0?Math.floor(remBytes/(hasCyr?2:1)):Math.ceil(remBytes/(hasCyr?2:1));
  lbl.innerText=remChars+' симв.';
  const over=(remBytes<0);
  lbl.style.color=over?'#fca5a5':(remBytes<30?'#fde047':'#e2e8f0');
  if(btn){btn.disabled=over;btn.style.background=over?'#7f1d1d':'#0284c7';}
}
function sendChat(m){const i=document.getElementById('chat_in'),t=i.value.trim();if(!t)return;if(m==='lora'&&new TextEncoder().encode(t).length>195){alert('Превышен лимит одного пакета LoRa (195 байт)!');return;}i.value='';updChatRemChars();fetch('/api/chat?mode='+m+'&to='+encodeURIComponent(document.getElementById('chat_to').value)+'&msg='+encodeURIComponent(t)).then(()=>refreshState());}
window.nodeSelLock={};
function toggleNode(id,c){window.nodeSelLock[id]={v:c,t:Date.now()+4000};fetch('/api/node_sel?id='+encodeURIComponent(id)+'&sel='+(c?'1':'0')).then(()=>refreshState());}
function copyKey(id){const el=document.getElementById(id),t=el.type;el.type='text';el.select();document.execCommand('copy');el.type=t;}
function togglePrivKey(){const el=document.getElementById('loraPrivKey');el.type=(el.type==='password')?'text':'password';}
function regenPkiKeys(){if(confirm('Сгенерировать новую пару ключей Curve25519? Старый публичный ключ перестанет работать.'))fetch('/api/gen_keys').then(r=>r.json()).then(d=>{document.getElementById('loraPrivKey').value=d.priv;document.getElementById('loraPubKey').value=d.pub;});}
function refreshState(){
  if(window.stBusy)return;
  window.stBusy=true;
  const ac=new AbortController(),tm=setTimeout(()=>ac.abort(),4500);
  fetch('/api/state',{signal:ac.signal}).then(r=>r.json()).then(s=>{
    document.getElementById('st_gps_t').innerText=s.gpsTime;document.getElementById('st_net_t').innerText=s.netTime;
    document.getElementById('st_lora_t').innerText=s.loraTime||'--:--:--';
    document.getElementById('st_esp_t').innerText=s.espTime||'--:--:--';
    document.getElementById('st_sys_t').innerText=new Date().toTimeString().slice(0,8);

    [1,2,3,4].forEach(i=>{const b=document.getElementById('sb_'+i);if(b)b.style.background=(s.tMan===i)?'#0284c7':((s.tAuto===i)?'#059669':'#334155');});
    document.getElementById('st_sats').innerText=s.sats;document.getElementById('st_acc').innerText=s.acc;
    document.getElementById('st_pwr').innerText=s.pwrStr||'';
    const taEl=document.getElementById('st_tmr_alm');
    if(s.taStr){taEl.style.display='block';taEl.innerText=s.taStr;}else{taEl.style.display='none';}
   document.getElementById('st_in').innerText=s.homeStr;
   const exEl=document.getElementById('st_ext_sens');if(exEl)exEl.innerHTML=s.extSensHtml||'Внешн.: --';
    const wMeta=c=>(c===undefined||c<0)?['','']:(c===0?['☀️ ','Ясно']:(c===1?['🌤️ ','Преимущественно ясно']:(c===2?['⛅ ','Переменная облачность']:(c===3?['☁️ ','Пасмурно']:(c===45||c===48?['🌫️ ','Туман']:((c>=51&&c<=57)?['🌦️ ','Морось']:((c>=61&&c<=67)||(c>=80&&c<=82)?['🌧️ ','Дождь / Ливень']:((c>=71&&c<=77)||(c>=85&&c<=86)?['❄️ ','Снег / Снегопад']:((c>=95&&c<=99)?['⛈️ ','Гроза']:['🌡️ ','Погода ('+c+')'])))))))));
    const wm=wMeta(s.wCode),icoEl=document.getElementById('st_out_ico');
    icoEl.textContent=wm[0];icoEl.title=wm[1];
    const wEl=document.getElementById('st_out_wnd');
    if(s.wSpd!==null&&s.wSpd!==undefined&&s.wDir>=0){
      const toDeg=(s.wDir+180)%360,dirs=['С','СВ','В','ЮВ','Ю','ЮЗ','З','СЗ'],dTxt=dirs[Math.floor(((toDeg+22)%360)/45)];
      wEl.innerHTML='<span style="display:inline-block;transform:rotate('+toDeg+'deg);font-weight:700;">↑</span> '+dTxt+' '+Number(s.wSpd).toFixed(1)+' м/с';
    }else{wEl.textContent='';}
    document.getElementById('st_out').innerText=s.netStr;
    const b1=s.b1||869,b2=s.b2||433,hasL2=!!s.l2en;
    const lora1Ok=(s.ldbg||'').indexOf('OK')>=0,lora2Ok=(s.l2dbg||'').indexOf('OK')>=0,loraOk=lora1Ok||lora2Ok;
    document.getElementById('st_ldbg').innerText=hasL2?(s.ldbg+' | '+s.l2dbg):s.ldbg;
    const mqCnt=(s.mq1en?1:0)+(s.mq2en?1:0)+(s.mq3en?1:0);
    let mqRow=s.mqtt?'ON':'OFF';
    if(mqCnt>1){
      const pArr=[];
      if(s.mq1en)pArr.push('1='+(s.mqtt?'ON':'офф'));
      if(s.mq2en)pArr.push('2='+(s.mq2?'ON':'офф'));
      if(s.mq3en)pArr.push('3='+(s.mq3?'ON':'офф'));
      mqRow=pArr.join(' ');
    }
    const l1Lbl=hasL2?('LoRa'+String(b1)[0]):'LoRa';
    const l2Html=hasL2?` | <span onclick="document.getElementById('traf_modal').style.display='flex'" style="cursor:pointer;color:#38bdf8;text-decoration:underline;">LoRa${String(b2)[0]} RX/TX: <b>${s.l2rx||0}/${s.l2tx||0}</b></span>`:'';
    document.getElementById('st_net_row').innerHTML=`IP: <b>${s.ip}</b> | MQTT: <b>${mqRow}</b> | <span onclick="document.getElementById('traf_modal').style.display='flex'" style="cursor:pointer;color:#38bdf8;text-decoration:underline;">${l1Lbl} RX/TX: <b>${s.lrx}/${s.ltx}</b></span>${l2Html}`;
    const anyMq=!!(s.mqtt||s.mq2||s.mq3),aiOk=!!s.aiOn,lanOk=!!s.ip&&s.ip!=='0.0.0.0';
    const dot=on=>`<span style="color:${on?'#4ade80':'#64748b'};">●</span>`;
    const loraHdr=hasL2?`LoRa ${b1} ${dot(lora1Ok)} | ${b2} ${dot(lora2Ok)}`:`${dot(lora1Ok)} LoRa`;
    let mqHdr=`${dot(s.mqtt)} MQTT`;
    if(mqCnt>1){
      const mp=[];
      if(s.mq1en)mp.push(`1 ${dot(s.mqtt)}`);
      if(s.mq2en)mp.push(`2 ${dot(s.mq2)}`);
      if(s.mq3en)mp.push(`3 ${dot(s.mq3)}`);
      mqHdr='MQTT '+mp.join(' | ');
    }
    document.getElementById('chat_hdr_bar').innerHTML=`Чат ( ${loraHdr} / ${mqHdr} / ${dot(aiOk)} ИИ / ${dot(lanOk)} Лок. )`;
    const bAir=document.getElementById('btn_send_air'),bAi=document.getElementById('btn_send_ai');
    bAir.disabled=!(loraOk||anyMq);bAir.style.background=(loraOk||anyMq)?'#0284c7':'#334155';
    bAi.disabled=!aiOk;bAi.style.background=aiOk?'#059669':'#334155';
    document.getElementById('btn_r1').innerText='Реле 1: '+(s.r1?'ON':'OFF');document.getElementById('btn_r2').innerText='Реле 2: '+(s.r2?'ON':'OFF');
    if(!window.userEditedForm){
      const mc=document.getElementById('manualCarousel'),mck=document.getElementById('manualClockMode'),al=document.getElementById('alarmEnabled');
      if(mc&&s.mCar!==undefined)mc.checked=!!s.mCar;
      if(mck&&s.mClk!==undefined)mck.checked=!!s.mClk;
      if(al&&s.almEn!==undefined)al.checked=!!s.almEn;
    }
    if(document.getElementById('st_lcnt'))document.getElementById('st_lcnt').innerText=s.lrx+'/'+s.ltx;
    const esc=v=>String(v).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
    const fmtSnr=v=>(v===undefined||v===null||v===0)?'-':Number(v).toFixed(1);
    const fmtAgo=sec=>(sec<60)?(sec+'с'):(sec<3600?Math.floor(sec/60)+'м':(sec<86400?Math.floor(sec/3600)+'ч':Math.floor(sec/86400)+'д'));
    window.lastState=s;
    renderChatBox(s);
    fetch('/api/nodes_state').then(r=>r.json()).then(ns=>{
      const roleMap={0:['CL','CLIENT',''],1:['CM','CLIENT_MUTE','🙊'],2:['RTR','ROUTER','📶'],3:['RTL','ROUTER_LATE','🔄'],4:['REP','REPEATER','📣'],5:['TRK','TRACKER','🧭'],6:['SENS','SENSOR','🌡'],7:['TAK','TAK','🗺'],8:['HID','CLIENT_HIDDEN','👻'],9:['LOST','LOST_AND_FOUND','🆘'],10:['TRK-T','TAK_TRACKER','🪐'],11:['RTC','ROUTER_CLIENT','🔂']};
      const nodeTier=n=>{const v=String(n.via||''),imp=(n.imp&&(v==='IMPORT'||v==='')),ag=n.ago||0,rf=(Number(n.rssi||0)!==0||Number(n.snr||0)!==0);if(imp||!n.live||ag>10800)return 2;if(ag<=900&&(rf||v.indexOf('MQTT')>=0||v==='IP'||v==='BLE'))return 0;return 1;};
      const sortedNodes=(ns.nodes||[]).slice().sort((a,b)=>(nodeTier(a)-nodeTier(b))||((b.fav?1:0)-(a.fav?1:0))||((a.ago||0)-(b.ago||0)));
      window.lastNodes=sortedNodes;
      if(!window.nodeDiagMap)window.nodeDiagMap={};
      const nowHm=new Date().toTimeString().slice(0,5);
      sortedNodes.forEach(n=>{
        if(!window.nodeDiagMap[n.id])window.nodeDiagMap[n.id]={sig:[],pwr:[],trace:null};
        const dm=window.nodeDiagMap[n.id];
        if(n.rssi!==0||n.snr!==0){
          const lastS=dm.sig[dm.sig.length-1];
          if(!lastS||lastS.rssi!==n.rssi||lastS.snr!==n.snr)dm.sig.push({t:nowHm,rssi:n.rssi,snr:n.snr});
          if(dm.sig.length>24)dm.sig.shift();
        }
        if(n.bat>=0||n.bv>0.1){
          const lastP=dm.pwr[dm.pwr.length-1];
          if(!lastP||lastP.bat!==n.bat||Math.abs(lastP.bv-n.bv)>0.02)dm.pwr.push({t:nowHm,bat:n.bat,bv:n.bv});
          if(dm.pwr.length>24)dm.pwr.shift();
        }
      });
      document.getElementById('nodes_tbl').innerHTML=sortedNodes.map(n=>{
        const lk=window.nodeSelLock[n.id],isSel=(lk&&Date.now()<lk.t)?lk.v:!!n.sel,rl=roleMap[n.rl]||['CL','CLIENT',''],ic=[];
        if(rl[2])ic.push(`<span title="Роль: ${rl[1]}">${rl[2]}</span>`);
        else if(n.hid)ic.push('<span title="Скрытый узел">👻</span>');
        const viaS=String(n.via||''),isImp=(n.imp&&(viaS==='IMPORT'||viaS===''));
        if(isImp)ic.push('<span title="Импорт">📥</span>');
        if(isSel)ic.push('<span title="Слайд">💾</span>');
        if(n.fav)ic.push('<span title="Избранный">⭐</span>');
        if(n.mut)ic.push('<span title="Без звука">🔇</span>');
        if(n.ign)ic.push('<span title="Игнор">🚫</span>');
        if(viaS==='IP'&&n.note)ic.push(`<span style="font-size:11px;color:#38bdf8;">${esc(n.note)}</span>`);
        const fmtDt=ep=>{if(!ep||ep<1700000000)return 'нет метки времени';const d=new Date(ep*1000);return String(d.getDate()).padStart(2,'0')+'.'+String(d.getMonth()+1).padStart(2,'0')+'.'+d.getFullYear()+' '+String(d.getHours()).padStart(2,'0')+':'+String(d.getMinutes()).padStart(2,'0');};
        const agoS=n.ago||0,hasRf=(Number(n.rssi||0)!==0||Number(n.snr||0)!==0),isLive=!!n.live;
        const hasLora=viaS.indexOf('LoRa')>=0,hasMq=viaS.indexOf('MQTT')>=0,rssiN=Number(n.rssi||0);
        const ipMaxSec=Math.max(900,((parseInt(document.getElementById('ipAutoPollMin')?.value)||4)*60*2)+60);
        const maxOnSec=(viaS==='IP')?ipMaxSec:900;
        const isGray=(isImp||!isLive||agoS>10800);
        const isOnline=!isGray&&agoS<=maxOnSec&&(hasRf||(hasMq&&!!s.mqtt)||(viaS==='IP'&&!!s.ip&&s.ip!=='0.0.0.0'&&!s.apMode)||(viaS==='BLE'));
        let chIco='';
        if(isImp)chIco='📥';
        else{if(hasLora)chIco+='📡';if(hasMq)chIco+='🌐';if(viaS==='IP')chIco+='📶';if(viaS==='BLE')chIco+='🔵';if(!chIco)chIco='•';}
        const cellTip=isImp?`Импортирована: ${fmtDt(n.ts)}`:`Отклик (${viaS||'эфир'}): ${fmtDt(n.ts)}`;
        const topRow=isOnline?`<b>${fmtAgo(agoS)}</b>`:'';
        const subRow=isOnline?'':`<div style="font-size:10.5px;color:#94a3b8;white-space:nowrap;">${chIco} ${fmtAgo(agoS)}</div>`;
        let sigHtml='- / -';
        if(isOnline){
          if(hasLora&&hasRf)sigHtml=`${n.rssi||'-'} / ${fmtSnr(n.snr)}`;
          else if(viaS==='IP')sigHtml=rssiN?`${rssiN} / 📶`:'📶';
          else if(viaS==='BLE')sigHtml=rssiN?`${rssiN} / 🔵`:'🔵';
          else if(hasMq)sigHtml='🌐';
        }
        const viaShow=isOnline?(viaS||'--'):'--',thShow=isOnline?n.th:'--';
        return `<tr style="${isGray?'opacity:0.65;':''}"><td><input type="checkbox" ${isSel?'checked':''} onchange="toggleNode('${n.id}',this.checked)"></td><td><b>${esc(n.alias||n.lname)}</b>${n.pki?' 🔒':''}</td><td><b>${esc(n.name)}</b></td><td title="${rl[1]}" style="color:#7dd3fc;font-weight:700;">${rl[0]}</td><td>${esc(n.id)}</td><td>${esc(viaShow)}</td><td style="max-width:92px;white-space:normal;line-height:1.25;font-size:11px;">${esc(thShow)}</td><td>${sigHtml}</td><td title="${cellTip}" style="line-height:1.2;cursor:help;">${topRow}${subRow}</td><td><button class="sec" style="margin:0;padding:2px 7px;" onclick="openNodeInfo('${n.id}')">Инфо</button></td><td style="max-width:74px;white-space:normal;font-size:13px;">${ic.join(' ')||'-'}</td></tr>`;
      }).join('');
      if(typeof drawLiveMapPreview==='function')drawLiveMapPreview(s);
      document.getElementById('home_nodes_tbl').innerHTML=sortedNodes.map(n=>`<tr><td>${esc(n.lname)}</td><td><b>${esc(n.name)}</b>${n.pki?' 🔒':''}</td><td>${esc(n.id)}</td><td>${esc(n.via)}</td><td>${n.rssi||'-'}</td><td>${fmtSnr(n.snr)}</td><td>${fmtAgo(n.ago||0)}</td></tr>`).join('');
      if(document.getElementById('nodeInfoModal').style.display==='flex'&&window.curInfoId)renderNodeInfoBody(window.curInfoId);
      const rxArr=(ns.rxLog||[]).slice().reverse(), txArr=(ns.txLog||[]).slice().reverse();
      document.getElementById('rx_log_box').innerHTML=rxArr.length?rxArr.map(x=>`<div>${esc(x)}</div>`).join(''):'<div style="color:#64748b;">Жду данных...</div>';
      document.getElementById('tx_log_box').innerHTML=txArr.length?txArr.map(x=>`<div>${esc(x)}</div>`).join(''):'<div style="color:#64748b;">Жду данных...</div>';
      if(!window.seenDmIds)window.seenDmIds=new Set();
      if(!window.unreadDmPeers)window.unreadDmPeers=new Set();
      const curSelPeer=document.getElementById('chat_to')?.value||'broadcast';
      (s.chat||[]).forEach(m=>{
        if(m.p&&m.p!=='broadcast'&&!window.seenDmIds.has(m.id)){
          window.seenDmIds.add(m.id);
          if(curSelPeer!==m.p)window.unreadDmPeers.add(m.p);
        }
      });
      if(curSelPeer!=='broadcast')window.unreadDmPeers.delete(curSelPeer);
      const sel=document.getElementById('chat_to'),cv=sel.value;
      sel.innerHTML='<option value="broadcast">Общий канал</option>'+sortedNodes.map(n=>`<option value="${n.id}">${window.unreadDmPeers.has(n.id)?'📩 ':''}ЛС: ${n.name}</option>`).join('');
      if([...sel.options].some(o=>o.value===cv))sel.value=cv;
      const hasUnreadDm=window.unreadDmPeers.size>0;
      const dmBadge=document.getElementById('dm_new_badge');
      if(dmBadge)dmBadge.style.display=hasUnreadDm?'inline':'none';
      sel.style.borderColor=hasUnreadDm?'#f59e0b':'#475569';
    }).catch(()=>{});
  }).catch(()=>{}).finally(()=>{clearTimeout(tm);window.stBusy=false;});
}

window.chatSelMode=false;window.chatSelIds=new Set();window.chatTransCache={};
function switchToPeerDm(peerId){
  if(!peerId||peerId==='broadcast')return;
  const sel=document.getElementById('chat_to');
  if(![...sel.options].some(o=>o.value===peerId)){
    const o=document.createElement('option');o.value=peerId;o.text='ЛС: '+peerId;sel.appendChild(o);
  }
  sel.value=peerId;
  if(window.lastState)renderChatBox(window.lastState);
  document.getElementById('chat_in').focus();
}
function renderChatBox(s){
  const cb=document.getElementById('chat_box');if(!cb)return;
  const esc=v=>String(v||'').replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
  const curPeer=document.getElementById('chat_to')?.value||'broadcast';
  const list=(s.chat||[]).filter(m=>(m.p||'broadcast')===curPeer);
  const lastId=list.length?list[list.length-1].id:0;
  const hasNew=(window.lastChatTopId!==lastId);
  const atBot=hasNew||((cb.scrollHeight-cb.scrollTop-cb.clientHeight)<56);
  window.lastChatTopId=lastId;
  const b1=s.b1||869,b2=s.b2||433,hasL2=!!s.l2en;
  const mqCnt=(s.mq1en?1:0)+(s.mq2en?1:0)+(s.mq3en?1:0);
  cb.innerHTML=list.map(m=>{
    const v=m.v||0;
    let tag='';
    if(v){
      const parts=[];
      if(hasL2){
        if(v&16)parts.push(`<b style="color:#4ade80">L${b2}</b>`);
        else parts.push(`<b style="color:${(v&1)?'#4ade80':'#475569'}">L${b1}</b>`);
      }else{
        parts.push(`<b style="color:${(v&1)?'#4ade80':'#475569'}">L</b>`);
      }
      if(mqCnt<=1){
        parts.push(`<b style="color:${(v&2)?'#f59e0b':'#475569'}">M</b>`);
      }else{
        if(s.mq1en)parts.push(`<b style="color:${(v&2)?'#f59e0b':'#475569'}">M1</b>`);
        if(s.mq2en)parts.push(`<b style="color:${(v&4)?'#fbbf24':'#475569'}">M2</b>`);
        if(s.mq3en)parts.push(`<b style="color:${(v&8)?'#38bdf8':'#475569'}">M3</b>`);
      }
      tag=`[${parts.join('|')}] `;
    }
    const senderNode=(window.lastNodes||[]).find(n=>n.name===m.s||n.alias===m.s||n.lname===m.s);
    const clickPeer=(m.p&&m.p!=='broadcast')?m.p:(senderNode?senderNode.id:'');
    const sndHtml=clickPeer?`<b style="cursor:pointer;text-decoration:underline;" title="Открыть приватный чат с ${esc(m.s)}" onclick="switchToPeerDm('${clickPeer}')">${esc(m.s)}</b>`:`<b>${esc(m.s)}</b>`;
    const chkHtml=window.chatSelMode?`<input type="checkbox" ${window.chatSelIds.has(m.id)?'checked':''} onchange="toggleChatSel(${m.id},this.checked)" style="width:14px;height:14px;margin-right:5px;vertical-align:middle;">`:'';
    const trHtml=window.chatTransCache[m.id]?`<div style="font-size:11.5px;color:#7dd3fc;margin-left:14px;">🌐 ${esc(window.chatTransCache[m.id])}</div>`:'';
    const rxHtml=m.rx?`<div style="margin-left:14px;margin-top:2px;"><span style="background:#1e293b;border:1px solid #334155;border-radius:10px;padding:1px 6px;font-size:11.5px;">${esc(m.rx)}</span></div>`:'';
    return `<div class="msg" style="display:flex;align-items:flex-start;justify-content:space-between;gap:4px;padding:2px 0;border-bottom:1px solid rgba(51,69,85,.35);">
      <div style="flex:1;">${chkHtml}<b>[${esc(m.t)}]</b> ${tag}${sndHtml}: ${esc(m.txt)}${trHtml}${rxHtml}</div>
      <button type="button" style="margin:0;padding:0 5px;background:transparent;color:#94a3b8;font-size:15px;line-height:1.1;" onclick="openChatCtxMenu(event,${m.id})">⁞</button>
    </div>`;
  }).join('')+`<div style="height:22px;"></div>`||`<div style="color:#64748b;text-align:center;padding:20px 0;">${curPeer==='broadcast'?'Общий канал пуст':'Нет личных сообщений с этим узлом'}</div>`;
  if(atBot)requestAnimationFrame(()=>{cb.scrollTop=cb.scrollHeight;});
}

function openChatCtxMenu(ev,msgId){
  ev.stopPropagation();
  const m=(window.lastState?.chat||[]).find(x=>x.id===msgId);if(!m)return;
  const menu=document.getElementById('chat_ctx_menu');
  const ems=['👍','👎','😂','🔥','❤','😮'];
  const rowStyle='padding:5px 8px;cursor:pointer;border-radius:4px;display:flex;align-items:center;gap:7px;';
  menu.innerHTML=`<div style="display:flex;gap:4px;justify-content:space-between;padding-bottom:6px;margin-bottom:5px;border-bottom:1px solid #334155;">`+
    ems.map(e=>`<span style="cursor:pointer;font-size:16px;" onclick="sendChatReact(${msgId},'${e}')">${e}</span>`).join('')+
    `<span style="cursor:pointer;font-size:14px;background:#334155;border-radius:4px;padding:1px 6px;" title="Другой эмодзи" onclick="const c=prompt('Введите эмодзи:');if(c)sendChatReact(${msgId},c);">+</span></div>`+
    `<div style="${rowStyle}color:#94a3b8;font-size:11px;cursor:default;">🕒 ${m.dt||m.t}</div>`+
    `<div style="${rowStyle}" onmouseover="this.style.background='#334155'" onmouseout="this.style.background=''" onclick="replyChatMsg(${msgId})">↩️ Ответить</div>`+
    `<div style="${rowStyle}" onmouseover="this.style.background='#334155'" onmouseout="this.style.background=''" onclick="copyChatMsg(${msgId})">📋 Копировать</div>`+
    `<div style="${rowStyle}" onmouseover="this.style.background='#334155'" onmouseout="this.style.background=''" onclick="translateChatMsg(${msgId})">🌐 Перевести</div>`+
    `<div style="${rowStyle}" onmouseover="this.style.background='#334155'" onmouseout="this.style.background=''" onclick="enterChatSelectMode(${msgId})">☑️ Выбрать</div>`+
    `<div style="${rowStyle}color:#f87171;" onmouseover="this.style.background='#334155'" onmouseout="this.style.background=''" onclick="delChatMsg(${msgId})">🗑 Удалить</div>`;
  menu.style.left=Math.min(window.innerWidth-210,Math.max(10,ev.clientX-160))+'px';
  menu.style.top=Math.min(window.innerHeight-240,Math.max(10,ev.clientY+6))+'px';
  menu.style.display='block';
}
document.addEventListener('click',()=>{const m=document.getElementById('chat_ctx_menu');if(m)m.style.display='none';});
function sendChatReact(id,em){
  document.getElementById('chat_ctx_menu').style.display='none';
  const to=document.getElementById('chat_to')?.value||'broadcast';
  fetch('/api/chat_op?op=react&id='+id+'&to='+encodeURIComponent(to)+'&em='+encodeURIComponent(em)).then(()=>refreshState());
}
function replyChatMsg(id){
  document.getElementById('chat_ctx_menu').style.display='none';
  const m=(window.lastState?.chat||[]).find(x=>x.id===id);if(!m)return;
  const inp=document.getElementById('chat_in');inp.value=`> ${m.s}: ${m.txt.slice(0,30)} | `;inp.focus();
}
function copyChatMsg(id){
  document.getElementById('chat_ctx_menu').style.display='none';
  const m=(window.lastState?.chat||[]).find(x=>x.id===id);if(!m)return;
  const t=document.createElement('textarea');t.value=m.txt;document.body.appendChild(t);t.select();document.execCommand('copy');document.body.removeChild(t);
}
async function translateChatMsg(id){
  document.getElementById('chat_ctx_menu').style.display='none';
  const m=(window.lastState?.chat||[]).find(x=>x.id===id);if(!m)return;
  const isRu=/[а-яА-ЯёЁ]/.test(m.txt),pair=isRu?'ru|en':'en|ru';
  try{
    const host='api.mymemory.'+'translated.net';
    const u='https://'+host+'/get?q='+encodeURIComponent(m.txt)+'&langpair='+pair;
    const r=await fetch(u);const j=await r.json();
    if(j.responseData?.translatedText){window.chatTransCache[id]=j.responseData.translatedText;renderChatBox(window.lastState);}
  }catch(e){}
}
function enterChatSelectMode(id){
  document.getElementById('chat_ctx_menu').style.display='none';
  window.chatSelMode=true;window.chatSelIds.add(id);
  document.getElementById('chat_sel_bar').style.display='flex';
  document.getElementById('chat_sel_cnt').innerText=window.chatSelIds.size;
  renderChatBox(window.lastState);
}
function toggleChatSel(id,chk){
  if(chk)window.chatSelIds.add(id);else window.chatSelIds.delete(id);
  document.getElementById('chat_sel_cnt').innerText=window.chatSelIds.size;
}
function exitChatSelectMode(){
  window.chatSelMode=false;window.chatSelIds.clear();
  document.getElementById('chat_sel_bar').style.display='none';
  if(window.lastState)renderChatBox(window.lastState);
}
function copySelectedChat(){
  const txt=(window.lastState?.chat||[]).filter(m=>window.chatSelIds.has(m.id)).map(m=>`[${m.dt||m.t}] ${m.s}: ${m.txt}`).join('\n');
  const t=document.createElement('textarea');t.value=txt;document.body.appendChild(t);t.select();document.execCommand('copy');document.body.removeChild(t);
  exitChatSelectMode();
}
async function delSelectedChat(){
  for(const id of window.chatSelIds)await fetch('/api/chat_op?op=del&id='+id);
  exitChatSelectMode();refreshState();
}
function delChatMsg(id){
  document.getElementById('chat_ctx_menu').style.display='none';
  fetch('/api/chat_op?op=del&id='+id).then(()=>refreshState());
}
function toggleRelayLora(id,c){fetch('/api/node_cfg?id='+encodeURIComponent(id)+'&rel='+(c?'1':'0'));}

window.niMapZoom=14;
function renderNodeInfoBody(id){
  const n=(window.lastNodes||[]).find(x=>x.id===id);if(!n)return;
  const hwMap={0:'UNSET',39:'DIY_V1',43:'HELTEC_V3',44:'HELTEC_WSL_V3',110:'HELTEC_V4',9:'RAK4631',4:'TBEAM',2:'TLORA_V2',14:'T_ECHO'};
  const roleMap={0:'CLIENT',1:'CLIENT_MUTE',2:'ROUTER',3:'ROUTER_LATE',4:'REPEATER',5:'TRACKER',6:'SENSOR',7:'TAK',8:'CLIENT_HIDDEN',9:'LOST_AND_FOUND',10:'TAK_TRACKER',11:'ROUTER_CLIENT'};
  const nodeNum=n.id.startsWith('!')?parseInt(n.id.slice(1),16):0;
  const hwName=n.hws||(hwMap[n.hw]||('HW#'+(n.hw||0)));
  const fwTxt=n.fw||'не передана';
  const batTxt=(n.bat>100?'Сеть ⚡':(n.bat>=0?n.bat+'%':'--'))+(n.bv>0.1?` (${Number(n.bv).toFixed(2)}V)`:'');
  const hopsTxt=(n.hops>=0)?(n.hops===0?'Прямой (0)':n.hops+' прыж.'):'--';
  const fmtAgo=sec=>(sec<60)?(sec+' сек назад'):(sec<3600?Math.floor(sec/60)+' мин назад':(sec<86400?Math.floor(sec/3600)+' ч назад':Math.floor(sec/86400)+' дн назад'));
  const fmtFullDt=ep=>{if(!ep||ep<1700000000)return 'не зафиксировано';const d=new Date(ep*1000);return String(d.getDate()).padStart(2,'0')+'.'+String(d.getMonth()+1).padStart(2,'0')+'.'+d.getFullYear()+' '+String(d.getHours()).padStart(2,'0')+':'+String(d.getMinutes()).padStart(2,'0');};
  const echoTxt=n.imp?'Не отвечал (импорт)':`${fmtAgo(n.ago||0)} (${fmtFullDt(n.ts)})`;
  const impLine=n.imp?`<div>Статус базы: <b>📥 Импорт (${fmtFullDt(n.ts)})</b></div>`:`<div>В базе / отклик: <b>${fmtFullDt(n.ts)}</b></div>`;
  document.getElementById('ni_title').innerText=(n.alias||n.name)+' ('+n.id+')';
  document.getElementById('ni_body').innerHTML=`<div style="display:grid;grid-template-columns:1fr 1fr;gap:3px 8px;">`+
    `<div>Устройство / Платформа: <b>${hwName}</b></div><div>Прошивка (FW): <b>${fwTxt}</b></div>`+
    `<div>Роль: <b>${roleMap[n.rl]||'CLIENT'}</b></div><div>Прыжков: <b>${hopsTxt}</b></div>`+
    `<div>Длинное имя: <b>${n.lname}</b></div><div>Короткое: <b>${n.name}</b></div>`+
    `<div>ID / MAC: <b>${n.id}</b></div><div>Номер ноды: <b>${nodeNum||'--'}</b></div>`+
    `<div>Последний отклик: <b>${echoTxt}</b></div>${impLine}`+
    `<div>Транспорт: <b>${n.via}</b></div>`+
    `<div>RSSI / С/Ш: <b>${n.rssi} / ${n.snr}</b></div><div>Безопасность: <b>${n.pki?'🔒 PKI Curve25519':'🔑 PSK / Открытый'}</b></div></div>`+
    `<div style="margin-top:4px;border-top:1px solid #1e293b;padding-top:4px;">Показания: <b>${n.thFull||n.th}</b> | АКБ: <b>${batTxt}</b><br>Координаты: <b>${n.lat||0}, ${n.lon||0}</b>${n.alt?` (высота ${n.alt} м)`:''}<br>`+
    `Публичный ключ: <code style="font-size:10px;color:#4ade80;word-break:break-all;">${n.pk||'не получен'}</code></div>`;
  drawNodeMiniMap(n);
}
function drawNodeMiniMap(n){
  const cv=document.getElementById('ni_minimap');if(!cv)return;
  const ctx=cv.getContext('2d'),w=250,h=250;
  ctx.fillStyle='#09180d';ctx.fillRect(0,0,w,h);
  if(!n.lat||!n.lon||Math.abs(n.lat)<0.1){ctx.fillStyle='#64748b';ctx.font='12px sans-serif';ctx.fillText('Нет GPS-координат узла',42,128);return;}
  const z=window.niMapZoom,m=Math.pow(2,z),latR=n.lat*Math.PI/180;
  const fx=(n.lon+180)/360*m,fy=(1-Math.log(Math.tan(latR)+1/Math.cos(latR))/Math.PI)/2*m;
  const xt=Math.floor(fx),yt=Math.floor(fy),ox=Math.round(125-(fx-xt)*256),oy=Math.round(125-(fy-yt)*256);
  let loaded=0;
  for(let dx=-1;dx<=1;dx++)for(let dy=-1;dy<=1;dy++){
    const im=new Image();im.crossOrigin='anonymous';
    im.onload=()=>{ctx.drawImage(im,ox+dx*256,oy+dy*256,256,256);if(++loaded>=1){ctx.fillStyle='#22c55e';ctx.beginPath();ctx.arc(125,125,6,0,6.28);ctx.fill();ctx.strokeStyle='#fff';ctx.lineWidth=2;ctx.stroke();ctx.fillStyle='rgba(15,23,42,.85)';ctx.fillRect(6,6,155,18);ctx.fillStyle='#f8fafc';ctx.font='11px sans-serif';ctx.fillText(`${n.lat.toFixed(5)}, ${n.lon.toFixed(5)} (z${z})`,10,19);}};
    im.src=['https:','','tile.openstreetmap.org',z,(xt+dx+m)%m,yt+dy+'.png'].join('/');
  }
}
function zoomNodeMap(d){window.niMapZoom=Math.max(8,Math.min(18,window.niMapZoom+d));if(window.curInfoId)renderNodeInfoBody(window.curInfoId);}
function openNodeDm(){document.getElementById('nodeInfoModal').style.display='none';showTab(0);const sel=document.getElementById('chat_to');if([...sel.options].some(o=>o.value===window.curInfoId))sel.value=window.curInfoId;document.getElementById('chat_in').focus();}
function makeQrSvg(str){
  const N=29,g=Array.from({length:N},()=>Array(N).fill(null));
  const fnd=(r,c)=>{for(let i=-1;i<=7;i++)for(let j=-1;j<=7;j++)if(r+i>=0&&r+i<N&&c+j>=0&&c+j<N)g[r+i][c+j]=(i>=0&&i<=6&&j>=0&&j<=6&&(i===0||i===6||j===0||j===6||(i>=2&&i<=4&&j>=2&&j<=4)))?1:0;};
  fnd(0,0);fnd(0,N-7);fnd(N-7,0);
  for(let i=8;i<N-8;i++)g[6][i]=g[i][6]=(i%2===0)?1:0;
  for(let i=-2;i<=2;i++)for(let j=-2;j<=2;j++)g[22+i][22+j]=(Math.abs(i)===2||Math.abs(j)===2||(i===0&&j===0))?1:0;
  const enc=new TextEncoder().encode(str),bits=[0,1,0,0];
  const pushB=(v,l)=>{for(let i=l-1;i>=0;i--)bits.push((v>>i)&1);};
  pushB(enc.length,8);enc.forEach(b=>pushB(b,8));pushB(0,4);while(bits.length%8)bits.push(0);
  const cw=[];for(let i=0;i<bits.length;i+=8){let b=0;for(let j=0;j<8;j++)b=(b<<1)|bits[i+j];cw.push(b);}
  while(cw.length<55)cw.push(cw.length%2?17:236);
  const gfM=(a,b)=>{let r=0;for(let i=0;i<8;i++){if(b&1)r^=a;a=(a<<1)^(a&128?285:0);b>>=1;}return r;};
  const gen=[1,216,194,159,111,199,94,95,113,157,193,189,141,173,232,121],ecc=Array(15).fill(0);
  cw.forEach(b=>{const f=b^ecc[0];ecc.shift();ecc.push(0);for(let i=0;i<15;i++)ecc[i]^=gfM(gen[i+1],f);});
  const all=[...cw,...ecc];let bi=0,up=-1;
  for(let c=N-1;c>0;c-=2){if(c===6)c--;for(let k=0;k<N;k++){const r=up<0?(N-1-k):k;for(let dc=0;dc<2;dc++)if(g[r][c-dc]===null){const bit=(bi<all.length*8)?((all[bi>>3]>>(7-(bi&7)))&1):0;bi++;g[r][c-dc]=bit^(((r+c-dc)%2===0)?1:0);}}up=-up;}
  const fi=[1,1,1,0,1,1,1,1,1,0,0,0,1,0,0];
  for(let i=0;i<6;i++){g[8][i]=g[N-1-i][8]=fi[i];}g[8][7]=g[N-7][8]=fi[6];g[8][8]=fi[7];g[7][8]=fi[8];for(let i=9;i<15;i++){g[14-i][8]=g[8][N-15+i]=fi[i];}g[N-8][8]=1;
  let rc='';for(let r=0;r<N;r++)for(let c=0;c<N;c++)if(g[r][c])rc+=`<rect x="${c+2}" y="${r+2}" width="1" height="1" fill="#000"/>`;
  return `<svg width="165" height="165" viewBox="0 0 ${N+4} ${N+4}" shape-rendering="crispEdges"><rect width="100%" height="100%" fill="#fff"/>${rc}</svg>`;
}
function toggleNodeQr(){
  const b=document.getElementById('ni_qr_box');if(b.style.display==='flex'){b.style.display='none';return;}
  const n=(window.lastNodes||[]).find(x=>x.id===window.curInfoId);if(!n)return;
  const txt=`https://meshtastic.org{encodeURIComponent(n.id)}`;
  b.innerHTML=`${makeQrSvg(txt)}<div style="font-size:10px;word-break:break-all;margin-top:4px;"><b>${n.lname}</b> (${n.id})</div>`;b.style.display='flex';
}

function openNodeInfo(id){
  const n=(window.lastNodes||[]).find(x=>x.id===id);if(!n)return;
  if(window.nodeQueryTimer){clearInterval(window.nodeQueryTimer);window.nodeQueryTimer=null;}
  window.curInfoId=id;document.getElementById('ni_sn').value=n.name||'';document.getElementById('ni_alias').value=n.alias||'';
  document.getElementById('ni_note').value=n.note||'';
  document.getElementById('ni_fav').checked=!!n.fav;document.getElementById('ni_mut').checked=!!n.mut;document.getElementById('ni_ign').checked=!!n.ign;
  document.getElementById('ni_zone').value=n.zn||0;document.getElementById('ni_bridge').value=n.br||0;
  document.getElementById('ni_qr_box').style.display='none';
  if(document.getElementById('ni_nb_box'))document.getElementById('ni_nb_box').style.display='none';
  if(document.getElementById('ni_diag_box'))document.getElementById('ni_diag_box').style.display='none';
  const dm=(window.nodeDiagMap&&window.nodeDiagMap[id])||{};
  if(document.getElementById('btn_show_tr'))document.getElementById('btn_show_tr').style.display=dm.trace?'inline-block':'none';
  if(document.getElementById('btn_show_pw'))document.getElementById('btn_show_pw').style.display=((dm.pwr&&dm.pwr.length)||n.bat>=0||n.bv>0.1)?'inline-block':'none';
  const qSt=document.getElementById('ni_q_st');qSt.style.color='#fbbf24';qSt.innerText='Запросы в эфир (want_response):';
  renderNodeInfoBody(id);document.getElementById('nodeInfoModal').style.display='flex';
}

function saveNodeAlias(){
  const u='/api/node_cfg?id='+encodeURIComponent(window.curInfoId)+'&sn='+encodeURIComponent(document.getElementById('ni_sn').value)+'&alias='+encodeURIComponent(document.getElementById('ni_alias').value)+'&note='+encodeURIComponent(document.getElementById('ni_note').value)+'&zn='+document.getElementById('ni_zone').value+'&br='+document.getElementById('ni_bridge').value+'&fav='+(document.getElementById('ni_fav').checked?1:0)+'&mut='+(document.getElementById('ni_mut').checked?1:0)+'&ign='+(document.getElementById('ni_ign').checked?1:0);
  fetch(u).then(()=>refreshState());
}
function deleteCurNode(){
  const n=(window.lastNodes||[]).find(x=>x.id===window.curInfoId);if(!n)return;
  if(!confirm('Удалить узел '+(n.alias||n.lname||n.id)+' ('+n.id+') из базы?'))return;
  fetch('/api/node_del?id='+encodeURIComponent(n.id)).then(()=>{document.getElementById('nodeInfoModal').style.display='none';refreshState();});
}
function exportIpNeighborsJson(){
  if(!window.lastIpNeighbors||!window.lastIpNeighbors.data.length)return;
  const txt=JSON.stringify(window.lastIpNeighbors.data,null,2);
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([txt],{type:'application/json;charset=utf-8'}));
  a.download='neighbors_'+window.lastIpNeighbors.ip.replace(/\./g,'_')+'.json';a.click();
}
async function qNode(q){
  const n=(window.lastNodes||[]).find(x=>x.id===window.curInfoId),st=document.getElementById('ni_q_st');
  const ipSrc=n?(n.id+' '+n.lname+' '+n.note):'';
  const ipM=(n&&(n.via==='IP'||/\b\d{1,3}(?:\.\d{1,3}){3}\b/.test(ipSrc)))?ipSrc.match(/\b\d{1,3}(?:\.\d{1,3}){3}\b/):null;
  if(ipM){
    const host=ipM[0],mn=Math.max(1,Math.min(99,parseInt(document.getElementById('ipAutoPollMin')?.value)||4));
    st.innerText='ESP32 опрашивает '+host+'...';
    try{
      const r=await fetch('/api/ext_poll?ip='+encodeURIComponent(host)+'&min='+mn+'&q='+q);
      const d=await r.json();
      if(!d.ok){st.innerText='Ошибка ESP32 ('+host+'): '+(d.err||'нет ответа');return;}
      if(q===1)st.innerText='Профиль: '+d.ln+' ('+d.sn+') | ID: '+d.id+' | MAC: '+(d.mac||'--');
      else if(q===2)st.innerText='Геолокация: '+(n.lat||0)+', '+(n.lon||0);
      else if(q===3)st.innerText='Маршрут: ESP32 -> IP '+host+' (Прямой, 0 прыжков)';
      else if(q===4)st.innerText='Окружение: '+(d.env||d.th||'нет доп. датчиков среды');
      else if(q===6){st.innerText='Соседи: база узлов обновлена с '+host;}
      else st.innerText='Телеметрия: '+d.th;
      refreshState();
    }catch(e){st.innerText='Ошибка связи с ESP32: '+(e.message||e);}
    return;
  }
  const qNames={1:'Профиль/Ключ',2:'Геолокация',3:'Маршрут',4:'Окружение',5:'Телеметрия',6:'Соседи'};
  const qTitle=qNames[q]||'Запрос';
  st.style.color='#38bdf8';
  st.innerText='⏳ '+qTitle+': запрос отправлен в эфир LoRa, ждём отклик...';
  const targetId=window.curInfoId;
  const curN=(window.lastNodes||[]).find(x=>x.id===targetId);
  const prevAgo=curN?Number(curN.ago):-1;
  const startMs=Date.now();
  fetch('/api/node_query?id='+encodeURIComponent(targetId)+'&q='+q);
  if(window.nodeQueryTimer)clearInterval(window.nodeQueryTimer);
  window.nodeQueryTimer=setInterval(()=>{
    const el=document.getElementById('ni_q_st');
    const modalOpen=(document.getElementById('nodeInfoModal')?.style.display==='flex');
    if(!el||!modalOpen||window.curInfoId!==targetId){clearInterval(window.nodeQueryTimer);return;}
    const n=(window.lastNodes||[]).find(x=>x.id===targetId);
    const elapsed=Math.round((Date.now()-startMs)/1000);
    if(n && Number(n.ago) < 6 && (prevAgo < 0 || Number(n.ago) < prevAgo || elapsed >= 3)){
      el.style.color='#4ade80';
      el.innerText='✅ '+qTitle+': отработано по LoRa (RSSI: '+n.rssi+' dBm, SNR: '+n.snr+')';
      if(!window.nodeDiagMap)window.nodeDiagMap={};
      if(!window.nodeDiagMap[targetId])window.nodeDiagMap[targetId]={sig:[],pwr:[],trace:null};
      if(q===3){
        window.nodeDiagMap[targetId].trace={id:targetId,name:n.alias||n.name,hops:n.hops||0,rssi:n.rssi,snr:n.snr,dur:elapsed+'с',lat:n.lat,lon:n.lon,ts:new Date().toTimeString().slice(0,8)};
        if(document.getElementById('btn_show_tr'))document.getElementById('btn_show_tr').style.display='inline-block';
      }
      if(q===5&&document.getElementById('btn_show_pw'))document.getElementById('btn_show_pw').style.display='inline-block';
      clearInterval(window.nodeQueryTimer);
    } else if(elapsed >= 30){
      el.style.color='#f59e0b';
      el.innerText='⏱ '+qTitle+': ушло в эфир LoRa (нет ответа за 30с)';
      clearInterval(window.nodeQueryTimer);
    }
  }, 1500);
}
function showNodeDiagView(kind){
  const box=document.getElementById('ni_diag_box'),n=(window.lastNodes||[]).find(x=>x.id===window.curInfoId);
  if(!box||!n)return;
  const dm=(window.nodeDiagMap&&window.nodeDiagMap[n.id])||{sig:[],pwr:[],trace:null};
  box.style.display='block';
  if(kind==='trace'){
    const tr=dm.trace;
    if(!tr){box.innerHTML='<div style="color:#94a3b8;font-size:12px;">Трассировка для <b>'+(n.alias||n.name)+'</b> ещё не получена. Нажмите «🛤 Трассировка».</div>';return;}
    box.innerHTML=`<div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:5px;"><b style="color:#38bdf8;">🛤 Трассировка [${tr.ts}]: Я ↔ ${tr.name}</b><button type="button" class="sec" style="margin:0;padding:2px 6px;" onclick="this.parentNode.parentNode.style.display='none'">✕</button></div>
      <div style="font-size:12px;line-height:1.5;">Прямой путь: <b>Я</b> → (${tr.hops} прыж.) → <b>${tr.name}</b> [SNR: <b>${tr.snr} дБ</b>]<br>Обратный путь: <b>${tr.name}</b> → (${tr.hops} прыж.) → <b>Я</b> [RSSI: <b>${tr.rssi} дБм</b>]<br>Время доставки (Duration): <b>${tr.dur}</b></div>
      ${Math.abs(tr.lat)>0.1?`<button type="button" class="ok" style="margin-top:6px;padding:4px 9px;font-size:11.5px;" onclick="document.getElementById('nodeInfoModal').style.display='none';openGeoMap();">🗺 Показать маршрут на карте</button>`:''}`;
  } else if(kind==='sig'){
    const hist=dm.sig.length?dm.sig:[{t:'сейчас',rssi:n.rssi||-90,snr:n.snr||0}];
    const stepX=hist.length>1?Math.floor(420/(hist.length-1)):28;
    const ptsR=hist.map((p,idx)=>`${idx*stepX+10},${62-Math.max(5,Math.min(56,(p.rssi+135)*0.55))}`).join(' ');
    const ptsS=hist.map((p,idx)=>`${idx*stepX+10},${36-Math.max(-25,Math.min(25,p.snr*1.5))}`).join(' ');
    box.innerHTML=`<div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:4px;"><b style="color:#38bdf8;">📶 Сигнал (${n.alias||n.name}): RSSI ${n.rssi} дБм | SNR ${n.snr} дБ</b><button type="button" class="sec" style="margin:0;padding:2px 6px;" onclick="this.parentNode.parentNode.style.display='none'">✕</button></div>
      <svg width="100%" height="72" viewBox="0 0 440 72" style="background:#0f172a;border-radius:4px;"><polyline fill="none" stroke="#38bdf8" stroke-width="2" points="${ptsR}"/><polyline fill="none" stroke="#4ade80" stroke-width="2" points="${ptsS}"/></svg>
      <div style="font-size:10.5px;color:#94a3b8;">Синий: RSSI (дБм) | Зелёный: SNR (дБ) | Замеров узла: ${hist.length}</div>`;
  } else if(kind==='pwr'){
    const pHist=dm.pwr||[];
    const rows=pHist.slice().reverse().map(p=>`${p.t} | АКБ: ${p.bat>=0?p.bat+'%':'--'} | Напряжение: ${p.bv>0.1?p.bv.toFixed(2)+'V':'--'}`).join('\n');
    box.innerHTML=`<div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:4px;"><b style="color:#4ade80;">🔋 Телеметрия питания узла: ${n.alias||n.name} (${n.id})</b><button type="button" class="sec" style="margin:0;padding:2px 6px;" onclick="this.parentNode.parentNode.style.display='none'">✕</button></div>
      <div style="font-size:12px;margin-bottom:4px;">Текущий заряд: <b>${n.bat>100?'Сеть ⚡':(n.bat>=0?n.bat+'%':'--')}</b> | Напряжение: <b>${n.bv>0.1?n.bv.toFixed(2)+'V':'--'}</b></div>
      <pre style="margin:0;max-height:120px;overflow:auto;font-size:11px;color:#cbd5e1;white-space:pre-wrap;">${rows||'История телеметрии от этого узла пока не поступала'}</pre>`;
  }
}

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
    const shortTip=`<b>${lbl}</b> (${n.id}) | ${n.via} | ${dKm} км | RSSI:${n.rssi} SNR:${n.snr}`;
    const col=n.imp?'#64748b':((n.via==='LoRa')?'#22c55e':'#f59e0b');
    L.circle([n.lat,n.lon],{radius:1500,color:col,weight:1,fillOpacity:0.06}).addTo(window.lMap);
    L.marker([n.lat,n.lon],{icon:L.divIcon({className:'',html:mkLbl(lbl,col)})}).addTo(window.lMap).bindTooltip(shortTip,{sticky:true}).on('click',()=>{window.returnToGeoMap=true;document.getElementById('geoMapModal').style.display='none';openNodeInfo(n.id);});
    L.polyline([[bLat,bLon],[n.lat,n.lon]],{color:col,weight:1.5,dashArray:'4,4'}).addTo(window.lMap);
  });
  if(window.loadedGpxData){
    (window.loadedGpxData.wpts||[]).forEach(w=>{L.marker([w.lat,w.lon],{icon:L.divIcon({className:'',html:mkLbl('🚩 '+w.name,'#a855f7')})}).addTo(window.lMap).bindTooltip('Путевая точка: '+w.name);});
    (window.loadedGpxData.trks||[]).forEach(pts=>{if(pts.length>1)L.polyline(pts,{color:'#a855f7',weight:3}).addTo(window.lMap);});
  }
}
function exportNodesGpx(){
  const escX=s=>String(s||'').replace(/[<>&'"]/g,'');
  let x='<?xml version="1.0" encoding="UTF-8"?>\n<gpx version="1.1" creator="MeshNTP_Station" xmlns="http://topografix.com">\n';
  const bLat=parseFloat(document.getElementById('fixedLat').value)||55.1711,bLon=parseFloat(document.getElementById('fixedLon').value)||59.6508;
  x+=`  <wpt lat="${bLat.toFixed(6)}" lon="${bLon.toFixed(6)}"><name>BASE_STATION</name></wpt>\n`;
  (window.lastNodes||[]).filter(n=>Math.abs(n.lat)>0.1&&Math.abs(n.lon)>0.1).forEach(n=>{
    x+=`  <wpt lat="${Number(n.lat).toFixed(6)}" lon="${Number(n.lon).toFixed(6)}"><name>${escX(n.alias||n.name||n.id)}</name><desc>${escX(n.id+' '+n.via)}</desc></wpt>\n`;
  });
  (window.loadedGpxData?.wpts||[]).forEach(w=>{x+=`  <wpt lat="${w.lat.toFixed(6)}" lon="${w.lon.toFixed(6)}"><name>${escX(w.name)}</name></wpt>\n`;});
  (window.loadedGpxData?.trks||[]).forEach((pts,i)=>{
    if(pts.length>1){x+=`  <trk><name>Track_${i+1}</name><trkseg>\n`+pts.map(p=>`    <trkpt lat="${p[0].toFixed(6)}" lon="${p[1].toFixed(6)}"/>`).join('\n')+'\n  </trkseg></trk>\n';}
  });
  x+='</gpx>';
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([x],{type:'application/gpx+xml;charset=utf-8'}));a.download='mesh_waypoints.gpx';a.click();
}
async function importNodesGpx(inp){
  const f=inp.files[0];if(!f)return;
  const txt=await f.text();
  const doc=new DOMParser().parseFromString(txt,'text/xml');
  const wpts=[...doc.querySelectorAll('wpt')].map(w=>({lat:parseFloat(w.getAttribute('lat'))||0,lon:parseFloat(w.getAttribute('lon'))||0,name:w.querySelector('name')?.textContent||'WPT'})).filter(w=>Math.abs(w.lat)>0.1);
  const trks=[...doc.querySelectorAll('trkseg')].map(seg=>[...seg.querySelectorAll('trkpt')].map(p=>[parseFloat(p.getAttribute('lat'))||0,parseFloat(p.getAttribute('lon'))||0]).filter(c=>Math.abs(c[0])>0.1));
  window.loadedGpxData={wpts,trks};
  const fd=new FormData();fd.append('file',new Blob([txt],{type:'application/gpx+xml'}),'tracks.gpx');
  fetch('/api/fs_upload?drv=lfs&dir=/maps',{method:'POST',body:fd});
  renderGeoMap();
  alert(`Импортировано из GPX: ${wpts.length} путевых точек и ${trks.length} треков`);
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
  fetch('/api/fs_list?drv='+drv+'&dir='+encodeURIComponent(window.fsCurDir),{cache:'no-store'}).then(r=>r.json()).then(d=>{
    const srTot=((d.sramTot||327680)/1024),srFree=((d.sram||0)/1024),srUsed=Math.max(0,srTot-srFree);
    const psTot=((d.psramTot||0)/1024),psFree=((d.psram||0)/1024),psUsed=Math.max(0,psTot-psFree);
    const lfTot=((d.lfsTot||0)/1024),lfUsed=((d.lfsUsed||0)/1024);
    const sdTotM=((d.sdTot||0)/1024),sdUsedM=((d.sdUsed||0)/1024);
    document.getElementById('fs_stats').innerText=`SRAM: ${srFree.toFixed(1)} КБ свободно | PSRAM: ${psTot>0?(psFree.toFixed(1)+' КБ'):'0.0 КБ'} | LittleFS: ${lfUsed.toFixed(1)}/${lfTot.toFixed(0)} КБ | SD: ${d.sdOk?(sdUsedM.toFixed(1)+'/'+sdTotM.toFixed(1)+' МБ'):'нет'}`;
    const svgSram=`<svg width="16" height="16" viewBox="0 0 16 16" fill="none" stroke="#38bdf8" stroke-width="1.3"><rect x="4" y="4" width="8" height="8" rx="1"/><rect x="6" y="6" width="4" height="4" fill="#38bdf8"/><path d="M6 1v3M10 1v3M6 12v3M10 12v3M1 6h3M1 10h3M12 6h3M12 10h3"/></svg>`;
    const svgPsram=`<svg width="16" height="16" viewBox="0 0 16 16" fill="none" stroke="#38bdf8" stroke-width="1.3"><rect x="3" y="2" width="10" height="12" rx="1"/><path d="M1 4h2M1 8h2M1 12h2M13 4h2M13 8h2M13 12h2M5 5h6M5 8h6"/></svg>`;
    const svgLfs=`<svg width="16" height="16" viewBox="0 0 16 16" fill="none" stroke="#38bdf8" stroke-width="1.3"><path d="M2 4a1 1 0 0 1 1-1h3l1.5 1.5H13a1 1 0 0 1 1 1V12a1 1 0 0 1-1 1H3a1 1 0 0 1-1-1V4z"/><path d="M5 9h6"/></svg>`;
    const svgSd=`<svg width="16" height="16" viewBox="0 0 16 16" fill="none" stroke="#38bdf8" stroke-width="1.3"><path d="M4 2h5l3 3v9H4v-3l1-1V7L4 6V2z"/><path d="M6 4v2M8 4v2M10 5v1"/></svg>`;
    const mkWinDrive=(ico,label,subTxt,used,tot,ok)=>{
      const titleHtml=`<span style="display:inline-flex;align-items:center;gap:5px;font-weight:700;">${ico}<span>${label}</span></span>`;
      if(!ok||tot<=0){
        return `<div class="win-drv" style="opacity:0.65;"><div class="win-drv-top">${titleHtml}<span style="color:#94a3b8;">${subTxt}</span></div><div class="win-bar-track" style="background:#334155;"><span class="win-bar-pct" style="color:#cbd5e1;">--</span></div></div>`;
      }
      const pct=Math.min(100,Math.max(0,Math.round((used/tot)*100)));
      const fillCol=(pct>=88)?'#ef4444':'#0284c7';
      return `<div class="win-drv"><div class="win-drv-top">${titleHtml}<span>${subTxt}</span></div><div class="win-bar-track"><div class="win-bar-fill" style="width:${pct}%;background:${fillCol};"></div><span class="win-bar-pct">${pct}%</span></div></div>`;
    };
    const bBox=document.getElementById('fs_bars');
    if(bBox)bBox.innerHTML=
      mkWinDrive(svgSram,'SRAM',`${srUsed.toFixed(1)}/${srTot.toFixed(0)} КБ`,srUsed,srTot,true)+
      mkWinDrive(svgPsram,'PSRAM',psTot>0?`${psUsed.toFixed(1)}/${psTot.toFixed(0)} КБ`:'0.0 КБ',psUsed,psTot,psTot>0)+
      mkWinDrive(svgLfs,'LittleFS',`${lfUsed.toFixed(1)}/${lfTot.toFixed(0)} КБ`,lfUsed,lfTot,!!d.lfsOk)+
      mkWinDrive(svgSd,'microSD',d.sdOk?`${sdUsedM.toFixed(1)}/${sdTotM.toFixed(1)} МБ`:'нет',sdUsedM,sdTotM,!!d.sdOk);

    const arr=(d.items||[]).sort((a,b)=>(b.d-a.d)||a.n.localeCompare(b.n));window.fsItems=arr;
    document.getElementById('fs_tbl').innerHTML=arr.map(f=>{
      const fp=fsJoin(window.fsCurDir,f.n);
      const nm=f.d?`<span style="cursor:pointer;color:#fbbf24;font-weight:700;" onclick="fsCd('${fp}')">📁 ${f.n}</span>`:`<span>📄 ${f.n}</span>`;
      const aStr=f.a||'RW';
      const aTip=(aStr.includes('S')?'[S] Системный файл | ':'')+(aStr.includes('RW')?'[RW] Чтение и запись':'[R] Только чтение')+(aStr.includes('H')?' | [H] Скрытый':'');
      const attrHtml=`<span title="${aTip}" style="font-family:monospace;font-size:11px;padding:1px 5px;border-radius:4px;background:${f.sys?'rgba(245,158,11,0.18)':'#1e293b'};color:${f.sys?'#fbbf24':'#7dd3fc'};border:1px solid ${f.sys?'#d97706':'#334155'};">${aStr}</span>`;
      const act=f.d?`<button class="sec" style="margin:0;padding:2px 7px;" onclick="fsCd('${fp}')">Открыть</button>`:`<button class="sec" style="margin:0;padding:2px 7px;" onclick="viewFs('${fp}')">Просмотр</button>`;
      return `<tr><td><input type="checkbox" class="fs-cb" data-name="${f.n}" onchange="fsUpdateBtns()"></td><td>${nm}</td><td>${f.d?'Папка':'Файл'}</td><td>${attrHtml}</td><td>${f.d?'-':f.s+' Б'}</td><td>${act}</td></tr>`;
    }).join('')||'<tr><td colspan="6">Папка пуста</td></tr>';
    fsUpdateBtns();
  });
}

function repostDtnLine(drv,fp,lineIdx,targetCh){
  fetch(`/api/spool_repost?drv=${drv}&f=${encodeURIComponent(fp)}&idx=${lineIdx}&ch=${targetCh}`)
    .then(r=>r.text()).then(res=>{alert(res);viewFs(fp);refreshState();});
}
function viewFs(fp){
  const drv=document.getElementById('fs_drv').value;
  fetch('/api/fs_get?drv='+drv+'&f='+encodeURIComponent(fp)).then(r=>r.text()).then(t=>{
    const wrap=document.getElementById('fs_view_wrap'),v=document.getElementById('fs_view'),lc=document.getElementById('fs_lines_col');
    if(wrap)wrap.style.display='flex';
    const rawLines=t.split(/\r?\n/);
    if(lc){lc.innerHTML=rawLines.map((_,idx)=>'<div>'+(idx+1)+'</div>').join('');v.onscroll=()=>{lc.scrollTop=v.scrollTop;};}
    if(fp.endsWith('.jsonl')){
      const esc=s=>String(s||'').replace(/&/g,'&amp;').replace(/</g,'&lt;');
      const lines=t.split('\n').filter(x=>x.trim().startsWith('{'));
      v.innerHTML=`<div style="margin-bottom:6px;color:#38bdf8;font-family:sans-serif;"><b>Архив переписки (${fp}): ${lines.length} записей</b></div>`+
        lines.map((ln,idx)=>{
          try{
            const o=JSON.parse(ln);
            const dt=o.ts>1700000000?new Date(o.ts*1000).toLocaleString('ru-RU'):'--';
            const stBadge=`<span style="font-size:10px;color:#94a3b8;">[LoRa:${o.sl?'✔':'⏳'} MQ1:${o.s1?'✔':'⏳'} MQ2:${o.s2?'✔':'⏳'} MQ3:${o.s3?'✔':'⏳'}${o.rep?' ↻'+o.rep:''}]</span>`;
            return `<div style="border-bottom:1px solid #1e293b;padding:5px 0;font-family:sans-serif;font-size:12px;">
              <div><b style="color:#7dd3fc;">[${dt}]</b> <span style="color:#fbbf24;">(${esc(o.src)})</span> <b>${esc(o.from)} → ${esc(o.to)}:</b> ${esc(o.txt)}</div>
              <div style="display:flex;gap:4px;align-items:center;margin-top:3px;flex-wrap:wrap;">${stBadge}
                <button type="button" class="ok" style="margin:0 0 0 auto;padding:2px 6px;font-size:10.5px;" onclick="repostDtnLine('${drv}','${fp}',${idx},'lora')">📡 В LoRa</button>
                <button type="button" class="sec" style="margin:0;padding:2px 6px;font-size:10.5px;" onclick="repostDtnLine('${drv}','${fp}',${idx},'mq1')">🌐 MQ1</button>
                <button type="button" class="sec" style="margin:0;padding:2px 6px;font-size:10.5px;" onclick="repostDtnLine('${drv}','${fp}',${idx},'mq2')">🌐 MQ2</button>
                <button type="button" class="sec" style="margin:0;padding:2px 6px;font-size:10.5px;" onclick="repostDtnLine('${drv}','${fp}',${idx},'mq3')">🌐 MQ3</button>
              </div></div>`;
          }catch(e){return `<div>${esc(ln)}</div>`;}
        }).join('');
      return;
    }
    v.innerText=t;
  });
}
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
async function fsDelSel(){
  const s=fsGetSel();if(!s.length)return;
  const hasSys=s.some(n=>(window.fsItems.find(x=>x.n===n)?.sys));
  const msg=hasSys?'⚠️ ВНИМАНИЕ: выбраны СИСТЕМНЫЕ файлы [S] ('+s.join(', ')+')! Удалить их?':'Удалить выбранные ('+s.length+')?';
  if(!confirm(msg))return;
  const drv=document.getElementById('fs_drv').value;
  for(const n of s){await fetch('/api/fs_op?op=del&drv='+drv+'&p='+encodeURIComponent(fsJoin(window.fsCurDir,n)));}
  loadFsList();
}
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
  const cv=document.getElementById('map_prev_cv'),mCv=document.getElementById('map_prev_mono');if(!cv)return;
  const isSq=(document.getElementById('mapCropShape')?.value=='1'),w=isSq?72:96,h=isSq?72:48;
  if(cv.width!==w||cv.height!==h){cv.width=w;cv.height=h;cv.style.width=w+'px';cv.style.height=h+'px';if(mCv){mCv.width=w;mCv.height=h;mCv.style.width=w+'px';mCv.style.height=h+'px';}}
  const ctx=cv.getContext('2d');
  const lat=parseFloat(document.getElementById('fixedLat').value)||(s&&Math.abs(s.lat)>0.1?s.lat:55.1711);
  const lon=parseFloat(document.getElementById('fixedLon').value)||(s&&Math.abs(s.lon)>0.1?s.lon:59.6508);
  const scM=(s&&s.mapSc>30)?s.mapSc:200;
  const z=(s&&s.mapZm>0)?s.mapZm:Math.max(11,Math.min(18,Math.round(Math.log2(156543.03*Math.cos(lat*Math.PI/180)*72/scM))));
  const n=Math.pow(2,z),latR=lat*Math.PI/180,fx=(lon+180)/360*n,fy=(1-Math.log(Math.tan(latR)+1/Math.cos(latR))/Math.PI)/2*n;
  const xt=Math.floor(fx),yt=Math.floor(fy),u=`${z}/${xt}/${yt}/${w}x${h}`;
  const paint=(tiles)=>{
    ctx.save();ctx.fillStyle='#0b192c';ctx.fillRect(0,0,w,h);
    const hd=(s&&s.hdg>=0)?(-s.hdg*Math.PI/180):0;
    ctx.translate(w/2,h/2);ctx.rotate(hd);
    const ox=Math.round(-(fx-xt)*256),oy=Math.round(-(fy-yt)*256);
    tiles.forEach(t=>{if(t.im)ctx.drawImage(t.im,ox+t.dx*256,oy+t.dy*256,256,256);});
    (window.lastNodes||[]).filter(nd=>Math.abs(nd.lat)>0.1&&Math.abs(nd.lon)>0.1).forEach(nd=>{
      const dy=(nd.lat-lat)*111320,dx=(nd.lon-lon)*111320*Math.cos(latR);
      const px=(dx/scM)*(w/2),py=-(dy/scM)*(h/2);
      if(Math.abs(px)<w/2&&Math.abs(py)<h/2){ctx.fillStyle=(nd.via==='LoRa')?'#22c55e':'#f59e0b';ctx.beginPath();ctx.arc(px,py,2.5,0,6.28);ctx.fill();}
    });
    ctx.restore();
    if(mCv){const mc=mCv.getContext('2d'),id=ctx.getImageData(0,0,w,h),d=id.data,g=new Float32Array(w*h);for(let i=0;i<w*h;i++)g[i]=0.299*d[i*4]+0.587*d[i*4+1]+0.114*d[i*4+2];for(let y=0;y<h;y++)for(let x=0;x<w;x++){const idx=y*w+x,c=g[idx],r=x+1<w?g[idx+1]:c,dn=y+1<h?g[idx+w]:c,edge=Math.abs(c-r)+Math.abs(c-dn);const v=(edge>14||c>246)?255:(c<205?128:0),fin=(v===255||((v===128)&&((x+y)&1)===0))?255:0;d[idx*4]=d[idx*4+1]=d[idx*4+2]=fin;}mc.putImageData(id,0,0);(window.lastNodes||[]).filter(nd=>!nd.imp&&Math.abs(nd.lat)>0.1&&Math.abs(nd.lon)>0.1).forEach(nd=>{const dy=(nd.lat-lat)*111320,dx=(nd.lon-lon)*111320*Math.cos(latR),rx=dx*Math.cos(hd)-dy*Math.sin(hd),ry=dx*Math.sin(hd)+dy*Math.cos(hd),px=Math.round(w/2+(rx/scM)*(w/2)),py=Math.round(h/2-(ry/scM)*(h/2));if(px>2&&px<w-3&&py>2&&py<h-3){mc.fillStyle='#fff';mc.fillRect(px-2,py-2,5,5);mc.fillStyle='#000';mc.fillRect(px-1,py-1,3,3);mc.fillStyle='#fff';mc.fillRect(px,py,1,1);}});mc.fillStyle='#000';mc.fillRect(w/2-5,h/2-1,11,3);mc.fillRect(w/2-1,h/2-5,3,11);mc.fillStyle='#fff';mc.fillRect(w/2-4,h/2,9,1);mc.fillRect(w/2,h/2-4,1,9);if(isSq){mc.save();mc.setLineDash([3,3]);mc.strokeStyle='#38bdf8';mc.beginPath();mc.arc(w/2,h/2,w/2-2,0,6.28);mc.stroke();mc.restore();}}
    ctx.strokeStyle='#ef4444';ctx.lineWidth=1;ctx.beginPath();ctx.moveTo(w/2-4,h/2);ctx.lineTo(w/2+4,h/2);ctx.moveTo(w/2,h/2-4);ctx.lineTo(w/2,h/2+4);ctx.stroke();
    if(isSq){ctx.save();ctx.setLineDash([3,3]);ctx.strokeStyle='#38bdf8';ctx.beginPath();ctx.arc(w/2,h/2,w/2-2,0,6.28);ctx.stroke();ctx.restore();}
  };
  if(window.mapTileCache.u===u&&window.mapTileCache.tiles){paint(window.mapTileCache.tiles);return;}
  const tiles=[];let cnt=0;
  for(let dx=-1;dx<=1;dx++)for(let dy=-1;dy<=1;dy++){
    const item={dx,dy,im:null};tiles.push(item);
    const im=new Image();im.crossOrigin='anonymous';
    im.onload=()=>{item.im=im;cnt++;if(cnt>=1){window.mapTileCache={u,tiles};paint(tiles);}if(cnt===9)sendMapTileToEsp(tiles,z,fx,fy,xt,yt,s);};
    im.src=['https:','','tile.openstreetmap.org',z,(xt+dx+n)%n,yt+dy+'.png'].join('/');
  }
}
function sendMapTileToEsp(tiles,z,fx,fy,xt,yt,s){
  const ow=124,oh=44,tw=64,th=46;
  const c1=document.createElement('canvas');c1.width=ow;c1.height=oh;
  const g1=c1.getContext('2d');g1.fillStyle='#0b192c';g1.fillRect(0,0,ow,oh);
  const hd=(s&&s.hdg>=0)?(-s.hdg*Math.PI/180):0;
  g1.save();g1.translate(ow/2,oh/2);g1.rotate(hd);
  const ox=Math.round(-(fx-xt)*256),oy=Math.round(-(fy-yt)*256);
  tiles.forEach(t=>{if(t.im)g1.drawImage(t.im,ox+t.dx*256,oy+t.dy*256,256,256);});
  g1.restore();
  const c2=document.createElement('canvas');c2.width=tw;c2.height=th;
  const g2=c2.getContext('2d');g2.drawImage(c1,0,0,tw,th);
  const d1=g1.getImageData(0,0,ow,oh).data,d2=g2.getImageData(0,0,tw,th).data;
  const g=new Float32Array(ow*oh),out=new Uint8Array(682+2944);
  for(let i=0;i<ow*oh;i++)g[i]=0.299*d1[i*4]+0.587*d1[i*4+1]+0.114*d1[i*4+2];
  for(let y=0;y<oh;y++)for(let x=0;x<ow;x++){
    const idx=y*ow+x,c=g[idx],r=x+1<ow?g[idx+1]:c,dn=y+1<oh?g[idx+ow]:c,edge=Math.abs(c-r)+Math.abs(c-dn);
    if(edge>14||c>246||(c<205&&((x+y)&1)===0))out[idx>>3]|=(1<<(idx&7));
  }

  for(let i=0;i<tw*th;i++){const r=d2[i*4],gr=d2[i*4+1],b=d2[i*4+2];out[682+i]=(r&0xE0)|((gr>>3)&0x1C)|(b>>6);}
  let hex='';for(let i=0;i<out.length;i++)hex+=out[i].toString(16).padStart(2,'0');
  fetch('/api/map_tile',{method:'POST',headers:{'Content-Type':'text/plain'},body:hex});
}

function closeGeoMap(){
  document.getElementById('geoMapModal').style.display='none';
  if(window.returnToMapDet){
    window.returnToMapDet=false;
    openDetModal('map');
  }
}
function toggleMapCapture(){
  const ret=document.getElementById('map_reticle'),btn=document.getElementById('btn_cap_map');
  if(!window.mapCapMode){window.mapCapMode=true;ret.style.display='flex';btn.innerText='Зафиксировать в превью';btn.className='warn';}
  else{
    window.mapCapMode=false;ret.style.display='none';btn.innerText='Захват области для экрана';btn.className='ok';
    if(window.lMap){
      const c=window.lMap.getCenter(),z=window.lMap.getZoom();
      const scM=Math.max(40,Math.round(156543.03*Math.cos(c.lat*Math.PI/180)/Math.pow(2,z)*72));
      document.getElementById('fixedLat').value=c.lat.toFixed(8);document.getElementById('fixedLon').value=c.lng.toFixed(8);
      if(document.getElementById('mapSnapZoom'))document.getElementById('mapSnapZoom').value=z;
      window.mapTileCache.u='';
      fetch('/api/map_snap?lat='+c.lat.toFixed(8)+'&lon='+c.lng.toFixed(8)+'&sc='+scM+'&zm='+z).then(()=>{
        refreshState();
        if(window.returnToMapDet)closeGeoMap();
      });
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
window.helpDb.manual='<b>Полное руководство пользователя Mesh + NTP + AI Station:</b><ul style="margin:6px 0;padding-left:18px;">'+
'<li><b>1. Перенос настроек между платами (ZIP / JSON):</b> Кнопка <code>📦 ZIP</code> в шапке сохраняет архив <code>mesh_station_cfg.zip</code>, где каждая вкладка лежит отдельным файлом (<code>01_lora_mqtt.json</code> .. <code>07_auto_bk.json</code>). При нажатии <code>📂 Импорт</code> открывается окно выбора — отметьте галочками только нужные вкладки (например, только «Реле и LED» при смене платы с Heltec V4 на C3/H4).</li>'+
'<li><b>2. Режимы карусели и часы:</b> Без галочки <code>Ручной (Р)</code> слайды идут по кругу. С галочкой <code>Ручной (Р)</code> + <code>Как часы</code> чередуются только Маскот и Часы (3..15 с). Без <code>Как часы</code> экран держит выбранный слайд.</li>'+
'<li><b>3. Диспетчер пинов (Реле и LED):</b> Пины, занятые датчиками, экраном или звуком, автоматически помечаются серым со статусом <code>Системный (занят)</code> и подсказкой совместимости.</li>'+
'<li><b>4. Карта и Радар:</b> Нажмите <code>Захватить область</code>, наведите рамку (Квадрат / Круг / Прямоугольник) и зафиксируйте — превью покажет картинку в выбранной цветности экрана (1/4/8/16 бит).</li></ul>'+
'<button type="button" class="ok" style="margin:4px 0 0 0;" onclick="exportCfgZip()">📦 Скачать полный архив настроек (.zip)</button>';
function syncManualMode(){window.userEditedForm=true;const v=document.getElementById('manualCarousel').checked?1:0,c=document.getElementById('manualClockMode').checked?1:0,r=Math.max(1,Math.min(9,parseInt(document.getElementById('manualClockRetMin')?.value)||2));fetch('/api/manual_mode?v='+v+'&c='+c+'&r='+r);}
const tabGroups=[
  {k:'01_lora_mqtt.json',n:'1. Мешка и MQTT (Радио, ключи PKI, брокер)',p:'p1'},
  {k:'02_sensors_gps.json',n:'2. Датчики и GPS (I2C, компас, координаты)',p:'p2'},
  {k:'03_display_tv.json',n:'3. Экраны и ТВ (Дисплеи, цветность, слайды, карта)',p:'p3'},
  {k:'04_relays_led.json',n:'4. Реле и LED (Шины I2C/SPI, приводы, индикаторы)',p:'p4'},
  {k:'06_assistant_net.json',n:'6. Ассистент и Сеть (ИИ, Wi-Fi, NTP, АКБ, звук)',p:'p6'},
  {k:'07_auto_bk.json',n:'7. Авто / БК (ДВС / EV-Мозг, ЦЗ, камеры, приборка)',p:'p7'},
  {k:'08_nodedb.json',n:'8. База узлов NodeDB (имена, координаты, ключи, заметки)',p:'nodedb'}
];
function buildTabSnapshot(panelId){
  if(panelId==='nodedb')return(window.lastNodes||[]).map(n=>({id:n.id,sn:n.name,ln:n.lname,al:n.alias||'',nt:n.note||'',via:n.via||'',lat:n.lat||0,lon:n.lon||0,rl:n.rl||0,hw:n.hw||0,hd:n.hid?1:0,fv:n.fav?1:0,mt:n.mut?1:0,ig:n.ign?1:0,zn:n.zn||0,br:n.br||0,pk:n.pk||''}));
  const pnl=document.getElementById(panelId),obj={};if(!pnl)return obj;
  pnl.querySelectorAll('input,select').forEach(el=>{if(el.id)obj[el.id]=(el.type==='checkbox')?el.checked:el.value;});
  return obj;
}
function exportCfgZip(){
  const files=tabGroups.map(g=>({name:g.k,data:new TextEncoder().encode(JSON.stringify(buildTabSnapshot(g.p),null,2))}));
  const crcT=new Uint32Array(256);for(let i=0;i<256;i++){let c=i;for(let k=0;k<8;k++)c=(c&1)?(0xEDB88320^(c>>>1)):(c>>>1);crcT[i]=c;}
  const crc32=b=>{let c=0xFFFFFFFF;for(let i=0;i<b.length;i++)c=crcT[(c^b[i])&0xFF]^(c>>>8);return(c^0xFFFFFFFF)>>>0;};
  let off=0;const parts=[],cd=[];
  files.forEach(f=>{
    const nb=new TextEncoder().encode(f.name),cr=crc32(f.data),sz=f.data.length;
    const lh=new Uint8Array(30+nb.length),dv=new DataView(lh.buffer);
    dv.setUint32(0,0x04034b50,true);dv.setUint16(4,20,true);dv.setUint32(14,cr,true);dv.setUint32(18,sz,true);dv.setUint32(22,sz,true);dv.setUint16(26,nb.length,true);lh.set(nb,30);
    parts.push(lh,f.data);
    const ch=new Uint8Array(46+nb.length),cv=new DataView(ch.buffer);
    cv.setUint32(0,0x02014b50,true);cv.setUint16(4,20,true);cv.setUint16(6,20,true);cv.setUint32(16,cr,true);cv.setUint32(20,sz,true);cv.setUint32(24,sz,true);cv.setUint16(28,nb.length,true);cv.setUint32(42,off,true);ch.set(nb,46);
    cd.push(ch);off+=lh.length+sz;
  });
  const cdSz=cd.reduce((a,b)=>a+b.length,0),eocd=new Uint8Array(22),ev=new DataView(eocd.buffer);
  ev.setUint32(0,0x06054b50,true);ev.setUint16(8,files.length,true);ev.setUint16(10,files.length,true);ev.setUint32(12,cdSz,true);ev.setUint32(16,off,true);
  const blob=new Blob([...parts,...cd,eocd],{type:'application/zip'}),a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download='mesh_station_cfg.zip';a.click();
}
window.impParsedMap={};
function triggerCfgImport(){const i=document.getElementById('cfg_imp_file');i.value='';i.click();}
async function handleCfgFile(inp){
  const f=inp.files[0];if(!f)return;
  const buf=await f.arrayBuffer(),u8=new Uint8Array(buf);
  window.impParsedMap={};
  if(u8[0]===0x50&&u8[1]===0x4B){
    const dv=new DataView(buf);let p=0;
    while(p+30<u8.length&&dv.getUint32(p,true)===0x04034b50){
      const comp=dv.getUint16(p+8,true),sz=dv.getUint32(p+18,true),nl=dv.getUint16(p+26,true),el=dv.getUint16(p+28,true);
      const nm=new TextDecoder().decode(u8.slice(p+30,p+30+nl)),raw=u8.slice(p+30+nl+el,p+30+nl+el+sz);
      p+=30+nl+el+sz;
      if(comp===0&&nm.endsWith('.json'))try{window.impParsedMap[nm]=JSON.parse(new TextDecoder().decode(raw));}catch(e){}
    }
  }else{
    try{const j=JSON.parse(new TextDecoder().decode(u8));tabGroups.forEach(g=>{window.impParsedMap[g.k]=j[g.k]||j;});}catch(e){alert('Ошибка чтения файла');return;}
  }
  const box=document.getElementById('imp_tabs_list');
  box.innerHTML=tabGroups.map(g=>{const has=!!window.impParsedMap[g.k];return `<label class="chk" style="margin:4px 0;${has?'':'opacity:0.45'}"><input type="checkbox" class="imp-cb" data-k="${g.k}" ${has?'checked':'disabled'}> ${g.n}</label>`;}).join('');
  document.getElementById('impModal').style.display='flex';
}
async function pushNodeDbArray(arr){
  if(!Array.isArray(arr)||!arr.length){alert('В источнике не найдены узлы');return;}
  const nowUtc=Math.floor(Date.now()/1000);
  await fetch('/api/nodedb_import?ts='+nowUtc,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(arr)});
  refreshState();alert('Импортировано узлов в NodeDB: '+arr.length);
}

function exportNodeDbFile(){
  const blob=new Blob([JSON.stringify(buildTabSnapshot('nodedb'),null,2)],{type:'application/json'});
  const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download='nodedb.json';a.click();
}
function importNodeDbFile(inp){
  const f=inp.files[0];if(!f)return;
  f.text().then(t=>{try{const j=JSON.parse(t);pushNodeDbArray(Array.isArray(j)?j:(j['08_nodedb.json']||[]));}catch(e){alert('Ошибка JSON');}});
}
function parseMeshtasticNodesJson(j){
  const raw=(j&&j.data&&j.data.nodes)?j.data.nodes:(j&&j.nodes?j.nodes:(Array.isArray(j)?j:Object.values(j||{})));
  return (Array.isArray(raw)?raw:Object.values(raw)).map(x=>{
    const u=x.user||x,p=x.position||x,id=u.id||x.id||(x.num?('!'+Number(x.num).toString(16).padStart(8,'0')):'');
    const lat=(p.latitude!==undefined)?p.latitude:((p.latitudeI!==undefined)?p.latitudeI/1e7:0);
    const lon=(p.longitude!==undefined)?p.longitude:((p.longitudeI!==undefined)?p.longitudeI/1e7:0);
    return {id,sn:u.shortName||u.sn||id.slice(-4),ln:u.longName||u.ln||'',lat:Number(lat)||0,lon:Number(lon)||0,rl:u.role||0,hw:u.hwModel||0,pk:u.publicKey||''};
  }).filter(x=>x.id&&x.id.startsWith('!'));
}
async function pullNodeDbWifi(){
  let raw=document.getElementById('ext_target')?.value.trim()||'';
  if(!raw){alert('Введите IP ноды (напр. 192.168.88.20) в поле над таблицей');return;}
  saveExtSensCfg();
  const base=raw.startsWith('http')?raw.replace(/\/+$/,''):('http://'+raw);
  try{
    const r=await fetch(base+'/json/nodes');
    if(r.ok&&(r.headers.get('content-type')||'').includes('json')){
      const j=await r.json();await pushNodeDbArray(parseMeshtasticNodesJson(j));return;
    }
  }catch(e){}
  try{
    const ac=new AbortController(),tm=setTimeout(()=>ac.abort(),3000);
      await fetch(base+'/api/v1/toradio',{method:'PUT',mode:'no-cors',body:new Uint8Array([0x18,0x89,0x05]),signal:ac.signal});clearTimeout(tm);
    clearTimeout(tm);
    const found=[];
    for(let k=0;k<80;k++){
      const fr=await fetch(base+'/api/v1/fromradio?all=true');
      if(!fr.ok)break;
      const buf=new Uint8Array(await fr.arrayBuffer());
      if(buf.byteLength===0)break;
      found.push(...decodeFromRadioChunk(buf));
    }
    await pushNodeDbArray(found);
  }catch(e){alert('Ошибка подключения к '+base+' (если браузер блокирует CORS, укажите localhost:8085 через Python-мост)');}
}
function decodeFromRadioChunk(u8,meta){
  const rdV=(b,o)=>{let r=0,s=0;while(o.i<b.length&&s<32){const v=b[o.i++];r|=(v&127)<<s;if(!(v&128))break;s+=7;}return r>>>0;};
  const rdF=(b,o)=>{const dv=new DataView(b.buffer,b.byteOffset+o.i,4).getFloat32(0,true);o.i+=4;return dv;};
  const out=[],pkts={};let o={i:0};
  const parseTel=(tb)=>{
    let to={i:0},bat=-1,bv=0,t=null,h=null,p=null,l=null,w=null;
    while(to.i<tb.length){
      const tt=rdV(tb,to),tf=tt>>3,tw=tt&7;
      if(tw===2&&tf===2){const dl=rdV(tb,to),endD=to.i+dl;while(to.i<endD&&to.i<tb.length){const dt=rdV(tb,to),df=dt>>3,dw=dt&7;if(dw===0&&df===1)bat=rdV(tb,to);else if(dw===5&&df===2&&to.i+4<=tb.length)bv=rdF(tb,to);else if(dw===0)rdV(tb,to);else if(dw===5)to.i+=4;else if(dw===2)to.i+=rdV(tb,to);else break;}}
      else if(tw===2&&tf===3){const el=rdV(tb,to),endE=to.i+el;while(to.i<endE&&to.i<tb.length){const et=rdV(tb,to),ef=et>>3,ew=et&7;if(ew===5&&to.i+4<=tb.length){const fv=rdF(tb,to);if(ef===1)t=fv;else if(ef===2)h=fv;else if(ef===3)p=fv*0.750062;else if(ef===11)l=fv;else if(ef===12)w=fv;}else if(ew===0)rdV(tb,to);else if(ew===2)to.i+=rdV(tb,to);else break;}}
      else if(tw===0)rdV(tb,to);else if(tw===5)to.i+=4;else if(tw===1)to.i+=8;else if(tw===2)to.i+=rdV(tb,to);else break;
    }
    return {bat,bv,t,h,p,l,w};
  };
  while(o.i<u8.length){
    const tag=rdV(u8,o),f=tag>>3,w=tag&7;
    if(w===2){
      const l=rdV(u8,o),sub=u8.slice(o.i,o.i+l);o.i+=l;
      if(f===2){
        let po={i:0},fromN=0,port=0,pay=null;
        while(po.i<sub.length){
          const pt=rdV(sub,po),pf=pt>>3,pw=pt&7;
          if(pw===5&&po.i+4<=sub.length){const v=new DataView(sub.buffer,sub.byteOffset+po.i,4).getUint32(0,true);po.i+=4;if(pf===1)fromN=v;}
          else if(pw===2&&pf===4){const dl=rdV(sub,po),db=sub.slice(po.i,po.i+dl);po.i+=dl;let do_={i:0};while(do_.i<db.length){const dt=rdV(db,do_),df=dt>>3,dw=dt&7;if(dw===0&&df===1)port=rdV(db,do_);else if(dw===2&&df===2){const pl=rdV(db,do_);pay=db.slice(do_.i,do_.i+pl);do_.i+=pl;}else if(dw===0)rdV(db,do_);else if(dw===5)do_.i+=4;else if(dw===2)do_.i+=rdV(db,do_);else break;}}
          else if(pw===0)rdV(sub,po);else if(pw===5)po.i+=4;else if(pw===1)po.i+=8;else if(pw===2)po.i+=rdV(sub,po);else break;
        }
        if(fromN&&port===67&&pay)pkts[fromN]=Object.assign(pkts[fromN]||{},parseTel(pay));
      }
      else if(f===3&&meta){let mo={i:0};while(mo.i<sub.length){const mt=rdV(sub,mo),mf=mt>>3,mw=mt&7;if(mw===0){const v=rdV(sub,mo);if(mf===1)meta.myNum=v;}else if(mw===2)mo.i+=rdV(sub,mo);else if(mw===5)mo.i+=4;else if(mw===1)mo.i+=8;else break;}}
      else if(f===13&&meta){let mo={i:0};while(mo.i<sub.length){const mt=rdV(sub,mo),mf=mt>>3,mw=mt&7;if(mw===2){const ml=rdV(sub,mo),rb=sub.slice(mo.i,mo.i+ml);mo.i+=ml;if(mf===1)meta.fw=new TextDecoder().decode(rb);}else if(mw===0){const v=rdV(sub,mo);if(mf===9)meta.hw=v;}else if(mw===5)mo.i+=4;else break;}}
      else if(f===4){
        let so={i:0},num=0,sn='',ln='',pk='',lat=0,lon=0,alt=0,rl=0,hw=0,bat=-1,bv=0,t=null,h=null,p=null,l=null,w=null,gas=null,iaq=-1;
        while(so.i<sub.length){
          const st=rdV(sub,so),sf=st>>3,sw=st&7;
          if(sw===0){const v=rdV(sub,so);if(sf===1)num=v;}
          else if(sw===2){
            const sl=rdV(sub,so),sb=sub.slice(so.i,so.i+sl);so.i+=sl;
            if(sf===2){let uo={i:0};while(uo.i<sb.length){const ut=rdV(sb,uo),uf=ut>>3,uw=ut&7;if(uw===2){const ul=rdV(sb,uo),rawB=sb.slice(uo.i,uo.i+ul);uo.i+=ul;if(uf===2)ln=new TextDecoder().decode(rawB);else if(uf===3)sn=new TextDecoder().decode(rawB);else if(uf===8&&ul===32)pk=btoa(String.fromCharCode(...rawB));}else if(uw===0){const uv=rdV(sb,uo);if(uf===5)hw=uv;else if(uf===7)rl=uv;}else if(uw===5)uo.i+=4;else if(uw===1)uo.i+=8;}}
            else if(sf===3){let po={i:0};while(po.i<sb.length){const pt=rdV(sb,po),pf=pt>>3,pw=pt&7;if(pw===5&&po.i+4<=sb.length){const dv=new DataView(sb.buffer,sb.byteOffset+po.i,4).getInt32(0,true);po.i+=4;if(pf===1)lat=dv/1e7;else if(pf===2)lon=dv/1e7;}else if(pw===0){const av=rdV(sb,po);if(pf===3)alt=av;}else if(pw===2)po.i+=rdV(sb,po);else break;}}
            else if(sf===6){let do_={i:0};while(do_.i<sb.length){const dt=rdV(sb,do_),df=dt>>3,dw=dt&7;if(dw===0&&df===1)bat=rdV(sb,do_);else if(dw===5&&df===2&&do_.i+4<=sb.length)bv=rdF(sb,do_);else if(dw===0)rdV(sb,do_);else if(dw===5)do_.i+=4;else if(dw===2)do_.i+=rdV(sb,do_);else break;}}
            else if(sf===7){let eo={i:0};while(eo.i<sb.length){const et=rdV(sb,eo),ef=et>>3,ew=et&7;if(ew===5&&eo.i+4<=sb.length){const fv=rdF(sb,eo);if(ef===1)t=fv;else if(ef===2)h=fv;else if(ef===3)p=fv*0.750062;else if(ef===4)gas=fv;else if(ef===11)l=fv;else if(ef===12)w=fv;}else if(ew===0){const iv=rdV(sb,eo);if(ef===5)iaq=iv;}else if(ew===2)eo.i+=rdV(sb,eo);else break;}}
          }else if(sw===5)so.i+=4;else if(sw===1)so.i+=8;
        }
        if(num)out.push({id:'!'+(num>>>0).toString(16).padStart(8,'0'),num,sn,ln,pk,lat,lon,alt,rl,hw,bat,bv,t,h,p,l,w,gas,iaq});
      }
    }else if(w===0){const v=rdV(u8,o);if(f===7&&meta&&(!meta.cfgId||v===meta.cfgId))meta.done=true;}else if(w===5)o.i+=4;else if(w===1)o.i+=8;else break;
  }
  out.forEach(n=>{const m=pkts[n.num];if(m){if(m.t!==null)n.t=m.t;if(m.h!==null)n.h=m.h;if(m.p!==null)n.p=m.p;if(m.l!==null)n.l=m.l;if(m.w!==null)n.w=m.w;if(m.bat>=0)n.bat=m.bat;if(m.bv>0.1)n.bv=m.bv;}});
  if(meta&&meta.myNum&&!out.some(x=>x.num===meta.myNum)&&pkts[meta.myNum]){const m=pkts[meta.myNum];out.push({id:'!'+(meta.myNum>>>0).toString(16).padStart(8,'0'),num:meta.myNum,sn:'',ln:'',pk:'',lat:0,lon:0,rl:0,hw:0,...m});}
  return out;
}
function saveIpPollCfg(){
  const en=document.getElementById('ipAutoPollEnabled')?.checked?1:0;
  const mn=Math.max(1,Math.min(99,parseInt(document.getElementById('ipAutoPollMin')?.value)||4));
  fetch('/api/ip_poll_cfg?en='+en+'&min='+mn);
}
function saveExtSensCfg(){const ip=document.getElementById('ext_target')?.value.trim()||'';localStorage.setItem('ext_sens_cfg',JSON.stringify({ip}));}
function loadExtSensCfg(){try{const c=JSON.parse(localStorage.getItem('ext_sens_cfg')||'{}');if(c.ip&&document.getElementById('ext_target'))document.getElementById('ext_target').value=c.ip;}catch(e){}}

window.lastExtPollLog='';
function setExtPollLog(txt){window.lastExtPollLog=txt||'';const el=document.getElementById('esm_log');if(el){el.innerText=window.lastExtPollLog;el.scrollTop=el.scrollHeight;}}
function copyExtPollLog(){const t=document.createElement('textarea');t.value=window.lastExtPollLog||'';document.body.appendChild(t);t.select();document.execCommand('copy');document.body.removeChild(t);}
function dlExtPollLog(){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([window.lastExtPollLog||''],{type:'text/plain;charset=utf-8'}));a.download='ext_sensor_log.txt';a.click();}
function showExtSensModal(title,html,logTxt){
  document.getElementById('esm_title').innerText=title;
  document.getElementById('esm_body').innerHTML=html;
  if(logTxt!==undefined)setExtPollLog(logTxt);
  document.getElementById('extSensModal').style.display='flex';
}

async function fetchOneExtSensor(rawHost,minVal,showUi){
  const hostOnly=rawHost.replace(/^https?:\/\//,'').split('/')[0];
  const tStart=Date.now();
  try{
    const er=await fetch('/api/ext_poll?ip='+encodeURIComponent(hostOnly)+'&min='+minVal+'&probe=1');
    const ej=await er.json();
    if(window.extPollTmr){clearInterval(window.extPollTmr);window.extPollTmr=null;}
    const elSec=((Date.now()-tStart)/1000).toFixed(1);
    if(ej.ok){
      window.pendingExtRec={id:hostOnly,sn:ej.sn||hostOnly.slice(-4),ln:ej.ln||('IP '+hostOnly),rl:6,via:'IP',live:1,nt:minVal+'м',t:ej.t??null,h:ej.h??null,p:ej.p??null,l:ej.l??null,w:ej.w??null,bat:ej.bat??-1};
      fillExtForm(window.pendingExtRec);
      if(document.getElementById('esm_proto_badge'))document.getElementById('esm_proto_badge').innerText='Движок: '+(ej.proto||'неизвестен');
      const nowT=new Date().toTimeString().slice(0,8);
      showExtSensModal('Датчик: '+ej.ln+' ('+hostOnly+' | '+nowT+')',`<div style="color:#4ade80;margin-bottom:4px;">✔ Опрошено ESP32 за <b>${elSec}с</b> | Движок: <b>${ej.proto}</b></div><div>ID: <b>${ej.id}</b> | IP: <b>${hostOnly}</b> | MAC: <b>${ej.mac||'--'}</b></div><div style="margin-top:4px;">Показания: <b>${ej.th}</b></div>`,ej.log);
      refreshState();
    }else{
      window.pendingExtRec={id:hostOnly,sn:hostOnly.slice(-4),ln:'IP '+hostOnly,rl:6,via:'IP',live:1,nt:minVal+'м',t:null,h:null,p:null,l:null,w:null,bat:-1};
      fillExtForm(window.pendingExtRec);
      showExtSensModal('Ошибка опроса: '+hostOnly,`<div style="color:#f87171;margin-bottom:4px;">✖ Нет данных с <b>${hostOnly}</b> (${elSec}с)</div><div><b>Причина:</b> ${ej.err||'нет ответа'}</div>`,ej.log);
    }
  }catch(e){
    if(window.extPollTmr){clearInterval(window.extPollTmr);window.extPollTmr=null;}
    showExtSensModal('Ошибка связи с ESP32',String(e.message||e),'');
  }
}

function fillExtForm(r){
  const f=document.getElementById('esm_form');if(!f)return;f.style.display='block';
  const ex=(window.lastNodes||[]).find(x=>x.id===r.id);
  document.getElementById('esm_ln').value=(ex&&(ex.alias||ex.lname))?(ex.alias||ex.lname):(r.ln||'');
  document.getElementById('esm_sn').value=(ex&&ex.name)?ex.name.slice(0,4):((r.sn||'').slice(0,4));
  document.getElementById('esm_rl').value=(ex&&ex.rl!==undefined)?String(ex.rl):((r.rl!==undefined)?String(r.rl):'6');
}

async function commitPendingExtRec(silent){
  if(!window.pendingExtRec)return;
  const mn=Math.max(1,Math.min(99,parseInt(document.getElementById('ipAutoPollMin')?.value)||4));
  const newLn=document.getElementById('esm_ln')?.value.trim()||window.pendingExtRec.ln;
  const newSn=document.getElementById('esm_sn')?.value.trim().slice(0,4)||window.pendingExtRec.sn;
  const newRl=parseInt(document.getElementById('esm_rl')?.value)||6;
  window.pendingExtRec.ln=newLn;window.pendingExtRec.al=newLn;window.pendingExtRec.sn=newSn;window.pendingExtRec.rl=newRl;window.pendingExtRec.nt=mn+'м';
  const b=document.getElementById('btn_commit_ext');if(b){b.disabled=true;b.innerText='⏳ Сохраняю...';}
  const ac=new AbortController(),tm=setTimeout(()=>ac.abort(),4000);
  try{
    await fetch('/api/nodedb_import',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify([window.pendingExtRec]),signal:ac.signal});
    await fetch('/api/node_cfg?id='+encodeURIComponent(window.pendingExtRec.id)+'&sn='+encodeURIComponent(newSn)+'&alias='+encodeURIComponent(newLn)+'&note='+encodeURIComponent(mn+'м')+'&rl='+newRl,{signal:ac.signal});
  }catch(e){}
  clearTimeout(tm);
  if(b){b.disabled=false;b.innerText='➕ Добавить / обновить';}
  if(!silent)document.getElementById('extSensModal').style.display='none';
  refreshState();
}


async function pollExtSensorsNow(showUi){
  saveExtSensCfg();
  const rawVal=document.getElementById('ext_target')?.value.trim()||'';
  if(rawVal&&!/\d+\.\d+\.\d+\.\d+/.test(rawVal)){
    fetch('/api/add_node?id='+encodeURIComponent(rawVal)+'&name=').then(()=>refreshState());return;
  }
  const list=rawVal?rawVal.split(',').map(s=>s.trim()).filter(Boolean):[];
  if(!list.length){document.getElementById('esm_form').style.display='none';showExtSensModal('Внешний датчик','Укажите IP-адрес, ID (!a1b2c374) или MAC в поле над таблицей.','');return;}
  const t0=Date.now(),nowT=new Date().toTimeString().slice(0,8);
  showExtSensModal('Опрос ESP32: '+list[0]+' ('+nowT+')','⏳ Прямой запрос с ESP32 на <b>'+list[0]+'</b>... <b id="esm_tmr">0.0с</b>','⏳ ['+nowT+'] Старт разведки на ESP32 -> '+list[0]+'...\n');
  if(window.extPollTmr)clearInterval(window.extPollTmr);
  window.extPollTmr=setInterval(()=>{const el=document.getElementById('esm_tmr');if(el)el.innerText=((Date.now()-t0)/1000).toFixed(1)+'с';},100);
  const minVal=Math.max(1,Math.min(99,parseInt(document.getElementById('ipAutoPollMin')?.value)||4));
  await fetchOneExtSensor(list[0],minVal,true);
}

async function applySelectedImport(){
  for(const cb of document.querySelectorAll('.imp-cb:checked')){
    const data=window.impParsedMap[cb.dataset.k];if(!data)continue;
    if(cb.dataset.k==='08_nodedb.json'){await pushNodeDbArray(data);continue;}
    Object.keys(data).forEach(id=>{const el=document.getElementById(id);if(el){if(el.type==='checkbox')el.checked=!!data[id];else el.value=String(data[id]);}});
  }
  rebuildRelaysTable();syncMods();updBrightLabels();toggleEvMode(document.getElementById('car_powerType')?.value||'0');
  document.getElementById('impModal').style.display='none';
  alert('Выбранные вкладки применены! Нажмите «Сохранить и Перезагрузить», чтобы записать настройки в память платы.');
}

function applyAllGpioTitles(){
  const gMap={
    loraCsPin:'LoRa CS: Heltec V4.2/V4.3/V3 = 8 | S3 Mini = 10 | C3 = 7 | C5/C6 = 10 | H4 = 8 | Classic WROOM/WROVER = 5',
    loraDio1Pin:'LoRa DIO1: Heltec V4.2/V4.3/V3 = 14 | S3 Mini = 4 | C3 = 3 | C5/C6 = 3 | H4 = 2 | Classic = 26',
    loraRstPin:'LoRa RST: Heltec V4.2/V4.3/V3 = 12 | S3 Mini = 5 | C3 = 2 | C5/C6 = 2 | H4 = 3 | Classic = 14',
    loraBusyPin:'LoRa BUSY: Heltec V4.2/V4.3/V3 = 13 | S3 Mini = 6 | C3 = 10 | C5/C6 = 4 | H4 = 4 | Classic = 27',
    loraSckPin:'LoRa SCK: Heltec V4.2/V4.3/V3 = 9 | S3 Mini = 12 | C3 = 4 | C5/C6 = 6 | H4 = 10 | Classic = 18',
    loraMisoPin:'LoRa MISO: Heltec V4.2/V4.3/V3 = 11 | S3 Mini = 13 | C3 = 5 | C5/C6 = 5 | H4 = 11 | Classic = 19',
    loraMosiPin:'LoRa MOSI: Heltec V4.2/V4.3/V3 = 10 | S3 Mini = 11 | C3 = 6 | C5/C6 = 7 | H4 = 12 | Classic = 23',
    loraFemPwrPin:'FEM PWR: Heltec V4.2/V4.3 = 7 | V3 / S3 / C3 / C5 / C6 / H4 / Classic / DIY = 0',
    loraFemCsdPin:'FEM CSD: Heltec V4.2/V4.3 = 2 | V3 / S3 / C3 / C5 / C6 / H4 / Classic / DIY = 0',
    loraFemRxPin:'FEM RX_EN: Heltec V4.2 (GC1109) = 5 | V4.3 (KCT8103L) = 5 | DIY E22 = RXEN | без FEM = 0',
    loraFemTxPin:'FEM TX_EN: Heltec V4.2 (GC1109) = 46 | V4.3 (KCT8103L) = 0 | DIY E22 = TXEN | без FEM = 0',
    loraVextPin:'VEXT (LOW): Heltec V4.2/V4.3 = 36 | V3 = 21 | S3 / C3 / C5 / C6 / H4 / Classic / DIY = 0',
    sensorSdaPin:'I2C SDA: Heltec V4.2/V4.3/V3 = 17 | S3 / C3 / C5 / C6 = 8 | H4 = 1 | Classic = 21',
    sensorSclPin:'I2C SCL: Heltec V4.2/V4.3/V3 = 18 | S3 / C3 / C5 / C6 = 9 | H4 = 0 | Classic = 22',
    sensorDs18Pin:'1-Wire DS18B20: Heltec V4 = 19/20/37 | S3/C3/C5/C6/H4 = любой I/O | Classic = 4/16/17 (не 34..39)',
    sensorLightPin:'ADC Свет: S3 = 1..7 | C3/C5/C6 = 0..4 | H4 = 1..5 | Classic = 32..36, 39',
    sensorWindPin:'Анемометр: S3 = 1..7,19,20 | C3/C5/C6 = 0..5 | H4 = 1..5 | Classic = 32..35',
    sensorLiqPin1:'Уровень воды 1 (Trig/ADC): любой I/O (ADC: S3=1..7, C3/C5/C6=0..4, Classic=32..39)',
    sensorLiqPin2:'Уровень воды 2 (Echo): любой цифровой вход (Classic: 4..39)',
    gpsPwrPin:'GPS PWR: Heltec V4.2/V4.3 = 34 | прямое питание 3.3В = 0',
    gpsRxPin:'GPS RX: Heltec V4.2/V4.3 = 42 | S3/C3/C5/C6/H4/Classic = любой свободный I/O',
    gpsTxPin:'GPS TX: Heltec V4.2/V4.3 = 41 | S3/C3/C5/C6/H4/Classic = любой свободный I/O',
    extDispSdaMosi:'Экран MOSI/SDA: Heltec V4 = 45 (I2C=17) | S3 = 35 | C3 = 6 | C5/C6 = 7 | Classic = 13/23',
    extDispSclSclk:'Экран SCLK/SCL: Heltec V4 = 47 (I2C=18) | S3 = 36 | C3 = 4 | C5/C6 = 6 | Classic = 14/18',
    extDispCs:'Экран CS (I2C=0): Heltec V4 = 48 | S3 = 37 | C3 = 7 | C5/C6 = 10 | Classic = 15',
    extDispDc:'Экран DC (I2C=0): Heltec V4 = 15 | S3 = 38 | C3 = 1 | C5/C6 = 11 | Classic = 2',
    extDispRst:'Экран RST: Heltec V4 = 16 (встр. OLED V3/V4 = 21) | S3/C3/C5/C6/H4/Classic = любой I/O',
    extDispBl:'Экран BL: Heltec V4 = 6 | S3/C3/C5/C6/H4/Classic = любой свободный I/O (0=напрямую)',
    btnPin:'Кнопка PRG: Heltec V4/V3 = 0 | C3 = 9 | C5/C6/H4 = 9 | Classic = 0',
    launcherBtnPin:'Кнопка Лаунчера: Heltec V4 = 33 | S3/C3/C5/C6/H4/Classic = любой свободный I/O',
    touchPin1:'Тач CS / X+: S3/C3/C5/C6/H4/Classic = любой свободный I/O',
    touchPin2:'Тач IRQ / Y+: S3/C3/C5/C6/H4/Classic = любой свободный I/O',
    touchPin3:'Тач X- (только 4-пин резист., XPT2046 = 0): любой I/O',
    touchPin4:'Тач Y- (только 4-пин резист., XPT2046 = 0): любой I/O',
    usbDetectPin:'USB 5V Detect: любой I/O (0 = автоопределение по напряжению АКБ)',
    batAdcPin:'ADC АКБ: Heltec V4/V3 = 1 | C3 = 0 | C5/C6 = 0 | H4 = 1 | Classic = 35',
    solarAdcPin:'ADC Солнце: S3 = 2..7 | C3 = 1 | C5/C6 = 1 | H4 = 2 | Classic = 34',
    extBatAdcPin:'ADC Внеш. АКБ: S3 = 2..7 | C3/C5/C6 = 2..4 | Classic = 32..39',
    i2sBclkPin:'I2S BCLK: Heltec V4 = 38 | S3/C3/C5/C6/H4/Classic = любой I/O',
    i2sLrcPin:'I2S LRC: Heltec V4 = 39 | S3/C3/C5/C6/H4/Classic = любой I/O',
    i2sDinPin:'I2S DIN: Heltec V4 = 40 | S3/C3/C5/C6/H4/Classic = любой I/O',
    buzzerPin:'Бузер: любой свободный I/O (не 34..39 на Classic)',
    relay1Pin:'Реле 1: 1..48 ESP32 | 100..131 (PCA9685) | 200..231 (MCP23017)',
    relay2Pin:'Реле 2: 1..48 ESP32 | 100..131 (PCA9685) | 200..231 (MCP23017)',
    sdCsPin:'microSD CS: S3 = 21/48 | C3 = 21 | C5/C6 = 15 | H4 = 14 | Classic = 4/5',
    ledLoraPin:'LED LoRa (вспышка RX/TX): Heltec V4/V3 = 35 | C3 = 8 | Classic = 2 | 100..131 PCA9685 | 200..231 MCP',
    ledMqttPin:'LED MQTT (брокер): 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP23017',
    ledWifiPin:'LED Wi-Fi / AP: 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP23017',
    ledBlePin:'LED BLE (Bluetooth): 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP23017',
    ledGpsPin:'LED GPS (фикс спутников): 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP23017',
    ledUsbPin:'LED USB 5V (внешн. питание): 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP23017',
    ledChgPin:'LED Заряд АКБ (дублирует молнию на морде часов): 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP',
    ledBatPin:'LED Низкий заряд АКБ (дублирует грусть/разряд морды часов): 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP',
    ledAlarmPin:'LED Будильник (дублирует звонок морды часов): 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP',
    ledTimerPin:'LED Таймер (дублирует отсчёт морды часов): 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP',
    ledAiPin:'LED ИИ / Маскот (дублирует речь и эмоции морды часов): 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP',
    ledNetPin:'LED Интернет (доступ к сети): 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP23017',
    rgbRPin:'RGB-бар ИИ Красный (тревога/ошибка/нагрев морды часов): ШИМ 1..48 ESP32 или 100..131 PCA9685',
    rgbGPin:'RGB-бар ИИ Зелёный (спокойствие/норма морды часов): ШИМ 1..48 ESP32 или 100..131 PCA9685',
    rgbBPin:'RGB-бар ИИ Синий (речь/раздумья ИИ морды часов): ШИМ 1..48 ESP32 или 100..131 PCA9685'
  };
  Object.keys(gMap).forEach(id=>{const el=document.getElementById(id);if(el)el.title=gMap[id];});
  document.querySelectorAll('#p7 input[type="number"]').forEach(el=>{
    if(el.id.endsWith('Pin')||el.id.includes('Cs_'))el.title=(el.placeholder||'Пин Авто/БК')+': 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP23017';
  });
}

const savedPeerIp=localStorage.getItem('peer_nd_ip');if(savedPeerIp&&document.getElementById('peer_nd_ip'))document.getElementById('peer_nd_ip').value=savedPeerIp;
function initSysLedsGrid(){
  const box=document.getElementById('sys_leds_grid');if(!box)return;
  const defs=[
    ['ledLoraPin','LoRa (100)','Кр=TX/сбой, Зел=RX',''],['ledMqttPin','MQTT (101)','Брокер MQTT',''],
    ['ledWifiPin','Wi-Fi (102)','Сеть Wi-Fi/AP',''],['ledBlePin','BLE (103)','Канал BLE',''],
    ['ledGpsPin','GPS (104)','Фикс спутников',''],['ledUsbPin','USB (105)','Кр=заряд, Зел=данные',''],
    ['ledChgPin','Заряд (106)','Кр=заряд, Зел=100%, выкл=нет АКБ',''],['ledBatPin','АКБ внутр. (107)','>20% Зел, <=20% миг.Зел, <=10% миг.Кр','bat'],
    ['ledAlarmPin','Будил (108)','Будильник',''],['ledTimerPin','Тайм (109)','Таймер',''],
    ['ledAiPin','<b>ИИ ПК</b> (110)','Зел=связь с KoboldCpp, Кр=нет',''],['ledNetPin','NET (111)','Интернет / NTP',''],
    ['ledExtBatPin','Внеш. АКБ (115)','Зел=норма, миг.Кр=просадка','ext'],['ledSolarPin','Solar (116)','Зарядка или Люкс','sol']
  ];
  box.innerHTML=defs.map(([id,lbl,tip,adc],i)=>`<div style="background:#1e293b;border:1px solid #334155;border-radius:5px;padding:5px;">
    <div style="font-size:11.5px;color:#cbd5e1;margin-bottom:3px;" title="${tip}">${lbl}${adc?` <span class="qbtn" onclick="openAdcQuick('${adc}')" title="Настройка АЦП">⚙</span>`:''}</div>
    <div style="display:grid;grid-template-columns:1fr 1fr 1.45fr;gap:3px;">
      <input type="number" id="${id}" placeholder="Пин1" title="Пин 1 (Кр / Осн.): 1..48 ESP32 | 100..131 PCA9685 | 200..231 MCP" style="padding:3px 4px;margin:0;">
      <input type="number" id="ld2_${i}" placeholder="Пин2" title="Пин 2 (Зел / TX, 0=одноцветный)" style="padding:3px 4px;margin:0;">
      <select id="ldp_${i}" title="Тип и полярность диода для этого индикатора" style="padding:3px 2px;margin:0;font-size:11px;"><option value="0">1-цв</option><option value="1">Общ -</option><option value="2">Общ +</option><option value="3">2-пин↔</option></select>
    </div></div>`).join('');
}
function initExtI2cSlots(){
  const b=document.getElementById('ext_i2c_slots');if(!b)return;
  b.innerHTML=[0,1,2,3].map(i=>`<div style="display:grid;grid-template-columns:1.25fr 1fr 0.9fr auto auto;gap:3px;align-items:center;margin-top:3px;">
    <select id="esm_${i}" onchange="if(this.value!='0')document.getElementById('ess_${i}').checked=true;else document.getElementById('ess_${i}').checked=false;" style="padding:3px 2px;font-size:11.5px;"><option value="0">#${i+1}: Выкл</option><option value="1">SHT31 (0x44)</option><option value="2">SHT31 (0x45)</option><option value="3">SHT40/45 (0x44)</option><option value="4">BME280 (0x76)</option><option value="5">BME280 (0x77)</option></select>
    <input type="text" id="esa_${i}" maxlength="15" placeholder="Алиас (Улица/Масло)" style="padding:3px 5px;font-size:11.5px;">
    <select id="esz_${i}" style="padding:3px 2px;font-size:11px;"><option value="0">Без метки</option><option value="1">(дом)</option><option value="2" selected>(улица)</option><option value="3">(внутри)</option><option value="4">(снаружи)</option><option value="5">(авто)</option></select>
    <label class="chk" style="margin:0;font-size:11px;" title="Выводить отдельным слайдом на экран"><input type="checkbox" id="ess_${i}" style="width:14px;height:14px;margin-right:2px;">Экр</label>
    <label class="chk" style="margin:0;font-size:11px;" title="Транслировать в радиоэфир LoRa / MQTT"><input type="checkbox" id="esl_${i}" style="width:14px;height:14px;margin-right:2px;">LoRa</label>
  </div>`).join('');
}

function initNetAndMqtt6(){
  const ub=document.getElementById('user_band_ex_box'),lb=document.getElementById('lora_band_ex_box');
  if(ub&&lb){
    ub.innerHTML=[0,1,2,3].map(i=>`<div id="user_band_${i+3}" style="display:none;">
      <label>Роль устройства (Модуль #${i+3})</label><select id="rx_rl_${i}"><option value="0">CLIENT</option><option value="1">CLIENT_MUTE</option><option value="2">ROUTER</option><option value="3">ROUTER_LATE</option><option value="4">REPEATER</option><option value="5">TRACKER</option><option value="6">SENSOR</option><option value="7">TAK</option><option value="8">CLIENT_HIDDEN</option><option value="9">LOST_AND_FOUND</option><option value="10">TAK_TRACKER</option><option value="11">ROUTER_CLIENT</option></select>
      <label>Режим ретрансляции (#${i+3})</label><select id="rx_re_${i}"><option value="0">ALL (Все пакеты)</option><option value="1">ALL_SKIP_DECODING</option><option value="2">LOCAL_ONLY</option><option value="3">KNOWN_ONLY</option></select>
      <label>Имя Канала #${i+3} / Ключ PSK (Base64)</label><div style="display:flex;gap:4px;"><input type="text" id="rx_nm_${i}" value="LongFast"><input type="text" id="rx_pk_${i}" value="AQ=="></div>
      <div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:4px;"><label class="chk" style="margin:0;"><input type="checkbox" id="rx_up_${i}" checked> Uplink</label><label class="chk" style="margin:0;"><input type="checkbox" id="rx_dn_${i}" checked> Downlink</label><label class="chk" style="margin:0;"><input type="checkbox" id="rx_ok_${i}" checked> OK to MQTT</label></div>
      <label>Интервал NodeInfo (с) / Позиции (с) / Датчики (#${i+3})</label><div style="display:flex;gap:4px;"><input type="number" id="rx_bc_${i}" value="3600"><input type="number" id="rx_ps_${i}" value="3600"><select id="rx_tm_${i}"><option value="0">Выкл</option><option value="15">15 мин</option><option value="30">30 мин</option><option value="60">1 час</option></select></div>
    </div>`).join('');
    lb.innerHTML=[0,1,2,3].map(i=>`<div id="lora_band_${i+3}" style="display:none;">
      <div style="display:flex;gap:10px;flex-wrap:wrap;margin-top:4px;"><label class="chk" style="margin:0;"><input type="checkbox" id="rx_tx_${i}" checked> Передача TX #${i+3}</label><label class="chk" style="margin:0;"><input type="checkbox" id="rx_br_${i}" checked> Мост со всеми диапазонами</label></div>
      <label>Тип модуля #${i+3} / Частота (МГц) / Сдвиг (кГц)</label><div style="display:grid;grid-template-columns:1.35fr 1fr 70px;gap:4px;"><select id="rx_ct_${i}"><option value="0">0 - Нет (Выкл)</option><option value="1">1 - SX1262 (869/433/915)</option><option value="2">2 - E22-400M/900M</option><option value="3">3 - SX1278/76</option><option value="4">4 - SX1280 (LoRa 2.4 ГГц)</option><option value="5">5 - Внешний Wi-Fi (SPI/UART)</option><option value="6">6 - Радио-ресивер (433/868/FM)</option><option value="7">7 - Спутник / ИК / УЗ модем</option></select><input type="number" step="0.001" id="rx_fq_${i}" value="869.075" oninput="updBandBtnLabels()"><input type="number" step="0.5" id="rx_fo_${i}" value="0"></div>
      <label>Слот канала #${i+3} / Пресет модема</label><div style="display:grid;grid-template-columns:68px 1fr;gap:4px;"><input type="number" id="rx_cn_${i}" value="0"><select id="rx_mp_${i}"><option value="0">LongFast (SF11/BW250)</option><option value="1">LongSlow (SF12/BW125)</option><option value="2">LongModerate</option><option value="3">MediumFast</option><option value="4">ShortFast</option><option value="5">MediumSlow</option><option value="6">ShortSlow</option><option value="7">ShortTurbo</option></select></div>
      <label class="chk"><input type="checkbox" id="rx_cm_${i}"> Ручные BW / SF / CR (#${i+3})</label><div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:4px;"><select id="rx_bw_${i}"><option value="125">BW 125</option><option value="250" selected>BW 250</option><option value="500">BW 500</option></select><select id="rx_sf_${i}"><option value="7">SF 7</option><option value="8">SF 8</option><option value="9">SF 9</option><option value="10">SF 10</option><option value="11" selected>SF 11</option><option value="12">SF 12</option></select><select id="rx_cr_${i}"><option value="5" selected>CR 4/5</option><option value="6">CR 4/6</option><option value="7">CR 4/7</option><option value="8">CR 4/8</option></select></div>
      <label>TX (дБм) / TCXO / Ядро / RX Boost</label><div style="display:grid;grid-template-columns:54px 1fr 1fr 1fr;gap:4px;"><input type="number" id="rx_pw_${i}" value="20"><select id="rx_tc_${i}"><option value="1">1.8V</option><option value="2">2.4V</option><option value="3">3.0V</option><option value="4">3.3V</option><option value="0">ОТКЛ</option></select><select id="rx_ld_${i}"><option value="0">DC-DC</option><option value="1">LDO</option></select><select id="rx_rb_${i}"><option value="0">RX:ОТКЛ</option><option value="1">RX:ВКЛ</option><option value="2" selected>RX:Авто</option></select></div>
      <label>Пины SPI #${i+3} (CS, DIO1, RST, BUSY, SCK=0 общая, MISO, MOSI)</label><div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;"><input type="number" id="rx_p1_${i}" placeholder="CS"><input type="number" id="rx_p2_${i}" placeholder="DIO1"><input type="number" id="rx_p3_${i}" placeholder="RST"><input type="number" id="rx_p4_${i}" placeholder="BUSY"><input type="number" id="rx_p5_${i}" placeholder="SCK(0)"><input type="number" id="rx_p6_${i}" placeholder="MISO"><input type="number" id="rx_p7_${i}" placeholder="MOSI"></div>
      <label>Пины FEM #${i+3} (PWR, CSD, RX_EN, TX_EN)</label><div style="display:grid;grid-template-columns:repeat(4,1fr);gap:4px;"><input type="number" id="rx_f1_${i}" placeholder="PWR"><input type="number" id="rx_f2_${i}" placeholder="CSD"><input type="number" id="rx_f3_${i}" placeholder="RX_EN"><input type="number" id="rx_f4_${i}" placeholder="TX_EN"></div>
    </div>`).join('');
  }
  const bs=document.getElementById('bus_slots10_box');
  if(bs)bs.innerHTML=[0,1,2,3,4,5,6,7,8,9].map(i=>`<div style="background:#0f172a;border:1px solid #334155;border-radius:5px;padding:5px;margin-bottom:4px;">
    <div style="display:flex;gap:4px;align-items:center;margin-bottom:3px;"><b style="color:#38bdf8;font-size:11px;">#${i+1}</b><label class="chk" style="margin:0;font-size:11px;"><input type="checkbox" id="bs_en_${i}">Вкл</label>
    <select id="bs_dt_${i}" style="flex:1;margin:0;padding:3px;font-size:11px;"><option value="0">0-Выкл</option><option value="1">1-GPRS/2G/3G/4G модем</option><option value="2">2-Оптоволоконный трансивер</option><option value="3">3-MAX232 (RS-232 COM)</option><option value="4">4-MAX485 (RS-485 Modbus)</option><option value="5">5-Ethernet W5500 (RJ45)</option><option value="6">6-Радио / Аудио-ресивер</option><option value="7">7-Спутник / ИК / УЗ модем</option><option value="8">8-Расширитель SC16IS752 (2×UART)</option><option value="9">9-Мультиплексор TCA9548A (8×I2C)</option></select>
    <select id="bs_bt_${i}" onchange="updBusSlotHints(${i})" style="width:92px;margin:0;padding:3px;font-size:11px;"><option value="0">UART-1</option><option value="1">UART-2</option><option value="2">I2C-0</option><option value="3">I2C-1</option><option value="4">SPI-1</option><option value="5">SPI-2</option><option value="6">I2S</option><option value="7">Расшир.шина</option></select></div>
    <div style="display:grid;grid-template-columns:1.1fr 74px repeat(4,40px);gap:3px;"><input type="text" id="bs_lb_${i}" placeholder="Имя" style="padding:3px;font-size:11px;margin:0;"><input type="number" id="bs_bd_${i}" value="115200" title="Скорость UART (бод) или адрес I2C" style="padding:3px;font-size:11px;margin:0;"><input type="number" id="bs_p1_${i}" placeholder="RX" title="UART RX" style="padding:3px;font-size:11px;margin:0;"><input type="number" id="bs_p2_${i}" placeholder="TX" title="UART TX" style="padding:3px;font-size:11px;margin:0;"><input type="number" id="bs_p3_${i}" placeholder="PWR" title="RTS / Питание PWR" style="padding:3px;font-size:11px;margin:0;"><input type="number" id="bs_p4_${i}" placeholder="RST" title="CTS / Сброс RST" style="padding:3px;font-size:11px;margin:0;"></div></div>`).join('');
  const uh=document.getElementById('usb_hub8_box');
  if(uh)uh.innerHTML=`<div style="font-size:11px;color:#fbbf24;margin-bottom:4px;" title="ВНИМАНИЕ: жёсткие диски (HDD) подключать через USB-хаб ТОЛЬКО С ВНЕШНИМ ПИТАНИЕМ 5В 2А! Пусковой ток HDD сожжёт стабилизатор ESP32.">⚠️ Жесткий диск (HDD) подключать ТОЛЬКО С ВНЕШНИМ ПИТАНИЕМ хаба (5В 2А)!</div>`+[0,1,2,3,4,5,6,7].map(i=>`<div style="display:grid;grid-template-columns:55px 1.4fr 1fr;gap:4px;align-items:center;margin-bottom:3px;"><label class="chk" style="margin:0;font-size:11px;"><input type="checkbox" id="uh_en_${i}">Порт ${i+1}</label><select id="uh_dt_${i}" title="ВНИМАНИЕ: HDD подключать ТОЛЬКО С ВНЕШНИМ ПИТАНИЕМ хаба!" style="margin:0;padding:3px;font-size:11px;"><option value="0">0-Свободен</option><option value="1" title="HDD ТОЛЬКО С ВНЕШНИМ ПИТАНИЕМ 5В 2А!">1-Флешка / SSD / HDD (ТОЛЬКО С ВНЕШНИМ ПИТАНИЕМ!)</option><option value="2">2-Принтер (ESC-POS / PCL)</option><option value="3">3-Камера / Видеорегистратор (UVC)</option><option value="4">4-4G/3G/2G Модем / Смартфон</option><option value="5">5-USB-UART переходник</option><option value="6">6-Клавиатура / Сканер HID</option><option value="7">7-Нода Meshtastic (USB-Serial)</option><option value="8">8-RNode / Reticulum (KISS / HDLC)</option><option value="9">9-Аудиокарта / Гарнитура USB</option><option value="10">10-GPS / ГЛОНАСС приёмник (USB NMEA)</option><option value="11">11-Прямой мост с ПК (USB-CDC)</option><option value="12">12-Смартфон / Навигатор (USB-GPS / Диск)</option></select><input type="text" id="uh_lb_${i}" placeholder="Метка порта ${i+1}" style="margin:0;padding:3px;font-size:11px;"></div>`).join('');
  const mb=document.getElementById('mqtt_ex6_box');
  if(mb){
    let h='';
    for(let i=3;i<6;i++){
      h+='<div style="background:#0f172a;border:1px solid #334155;border-radius:5px;padding:5px;margin-bottom:4px;">';
      h+='<div style="display:flex;gap:6px;align-items:center;flex-wrap:wrap;"><b style="color:#7dd3fc;font-size:11.5px;">MQTT #'+(i+1)+'</b>';
      h+='<label class="chk" style="margin:0;font-size:11px;"><input type="checkbox" id="mcen_'+i+'">Активен</label>';
      h+='<label class="chk" style="margin:0;font-size:11px;"><input type="checkbox" id="mcbr_'+i+'" checked>Мост</label>';
      h+='<label class="chk" style="margin:0;font-size:11px;"><input type="checkbox" id="mcpx_'+i+'">Прокси</label>';
      h+='<label class="chk" style="margin:0;font-size:11px;"><input type="checkbox" id="mcenc_'+i+'" checked>Шифр</label>';
      h+='<label class="chk" style="margin:0;font-size:11px;"><input type="checkbox" id="mcjsn_'+i+'">JSON</label>';
      h+='<label class="chk" style="margin:0;font-size:11px;"><input type="checkbox" id="mctls_'+i+'">TLS</label>';
      h+='<label class="chk" style="margin:0;font-size:11px;"><input type="checkbox" id="mcpxc_'+i+'" checked>Прокси-кл.</label></div>';
      h+='<div style="display:grid;grid-template-columns:1.5fr 58px;gap:3px;margin-top:3px;"><input type="text" id="mcsv_'+i+'" placeholder="Сервер MQTT #'+(i+1)+'" style="padding:3px;font-size:11px;margin:0;"><input type="number" id="mcpt_'+i+'" value="1883" style="padding:3px;font-size:11px;margin:0;"></div>';
      h+='<div style="display:grid;grid-template-columns:1fr 1fr 1.2fr;gap:3px;margin-top:3px;"><input type="text" id="mcus_'+i+'" value="meshdev" style="padding:3px;font-size:11px;margin:0;"><input type="text" id="mcpw_'+i+'" value="large4cats" style="padding:3px;font-size:11px;margin:0;"><input type="text" id="mctp_'+i+'" value="msh/RU/#" style="padding:3px;font-size:11px;margin:0;"></div></div>';
    }
    mb.innerHTML=h;
  }
}
function openPwrDiag(){
  const s=window.lastState||{};
  fetch('/api/fs_get?drv=lfs&f=/logs/power_log.csv').then(r=>r.text()).then(t=>{
    const lines=t.split('\n').filter(Boolean).slice(-14).reverse().map(ln=>ln.replace(/^\d+;/,'')).join('\n');
    const body='<b>Текущая телеметрия питания станции:</b><br>'+(s.pwrStr||'нет данных')+
      '<br><br><b>Последние события журнала питания (хранение: '+(document.getElementById('pwrLogDays')?.value||30)+' сут.):</b>'+
      '<pre style="background:#020617;border:1px solid #334155;padding:6px;border-radius:5px;font-size:11px;max-height:190px;overflow:auto;">'+(lines||'Записей пока нет')+'</pre>';
    window.helpDb.pwr_diag=body;
    showHelp('pwr_diag');
  });
}
function updBusSlotHints(i){
  const b=parseInt(document.getElementById('bs_bt_'+i)?.value||0);
  const map={
    0:[['RX','UART RX'],['TX','UART TX'],['PWR','RTS / Питание PWR'],['RST','CTS / Сброс RST']],
    1:[['RX','UART-2 RX'],['TX','UART-2 TX'],['PWR','RTS / Питание PWR'],['RST','CTS / Сброс RST']],
    2:[['SDA','I2C-0 SDA (Данные)'],['SCL','I2C-0 SCL (Такт)'],['INT','Прерывание INT/IRQ'],['RST','Сброс RST / Адрес']],
    3:[['SDA','I2C-1 SDA (Данные)'],['SCL','I2C-1 SCL (Такт)'],['INT','Прерывание INT/IRQ'],['RST','Сброс RST / Адрес']],
    4:[['CS','SPI-1 CS (Выбор чипа)'],['SCK','SPI-1 SCK (Такт)'],['MISO','SPI-1 MISO (Вход)'],['MOSI','SPI-1 MOSI (Выход)']],
    5:[['CS','SPI-2 CS (Выбор чипа)'],['SCK','SPI-2 SCK (Такт)'],['MISO','SPI-2 MISO (Вход)'],['MOSI','SPI-2 MOSI (Выход)']],
    6:[['BCLK','I2S BCLK (Такт)'],['LRC','I2S LRC / WS'],['DIN','I2S DIN / DOUT'],['EN','I2S MCLK / SD_EN']],
    7:[['CH','Канал / Адрес расширителя'],['P1','Пин 1 расширителя'],['P2','Пин 2 расширителя'],['P3','Пин 3 расширителя']]
  };
  const cfg=map[b]||map[0];
  for(let k=0;k<4;k++){const el=document.getElementById('bs_p'+(k+1)+'_'+i);if(el){el.placeholder=cfg[k][0];el.title=cfg[k][1];}}
}
initNetAndMqtt6();loadExtSensCfg();initExtI2cSlots();initSysLedsGrid();initCarUi();finishCarUi();initBusAndRelays();applyAllGpioTitles();loadCfg();refreshState();setInterval(refreshState,2500);

</script></body></html>
)rawliteral";
String jsonEsc(const String &s) {
  String out = ""; out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = (uint8_t)s[i];
    if (c == '\\') out += "\\\\";
    else if (c == '"') out += "\\\"";
    else if (c == '\n') out += "\\n";
    else if (c >= 0x20) out += (char)c;
  }
  return out;
}

String lookupArpMac(const String &ipStr) {
  ip4_addr_t ip4;
  if (!ip4addr_aton(ipStr.c_str(), &ip4)) return "";
  struct eth_addr *ethRet = nullptr;
  const ip4_addr_t *ipRet = nullptr;
  if (etharp_find_addr(netif_default, &ip4, &ethRet, &ipRet) >= 0 && ethRet != nullptr) {
    char mb[20];
    snprintf(mb, sizeof(mb), "%02X:%02X:%02X:%02X:%02X:%02X",
      ethRet->addr[0], ethRet->addr[1], ethRet->addr[2], ethRet->addr[3], ethRet->addr[4], ethRet->addr[5]);
    return String(mb);
  }
  return "";
}

String runSingleIpSensorPoll(String ip, int minV, bool fullProbe, bool applyToDb) {
  ip.trim();
  unsigned long stMs = millis();
  String pLog = "[" + formatTimeHMS(getActiveLocalTime()) + " | 0ms] ESP32 -> http://" + ip + "\n";
  if (ip.length() < 7 || WiFi.status() != WL_CONNECTED) {
    return "{\"ok\":0,\"err\":\"Нет Wi-Fi подключения или неверный IP\",\"log\":\"" + jsonEsc(pLog) + "\"}";
  }
  LoraNodeData* cached = nullptr;
  for (auto &n : state.loraNodes) if (n.id == ip) { cached = &n; break; }
  String curMac = lookupArpMac(ip);
  if (cached != nullptr && !fullProbe && cached->ipProtoType > 0) {
    if (strlen(cached->ipMac) > 0 && curMac.length() > 0 && curMac != String(cached->ipMac)) {
      pLog += "[DHCP] MAC сменился (" + String(cached->ipMac) + " -> " + curMac + "), запускаю полную разведку!\n";
      fullProbe = true;
    }
  } else { fullProbe = true; }
  HTTPClient http; http.setConnectTimeout(1800); http.setTimeout(2500);
  uint8_t detType = fullProbe ? 0 : cached->ipProtoType;
  String detEng = fullProbe ? "" : String(cached->ipEngineName);
  String detPath = fullProbe ? "" : String(cached->ipEndpoint);
  String sn = "", ln = "", nId = ip;
  float tV = NAN, hV = NAN, pV = NAN, lV = NAN, wV = NAN, bvV = 0.0f;
  int batV = -1, co2V = -1, pm25V = -1; uint8_t hwM = 0;
  uint32_t savedNum = (!fullProbe && cached != nullptr) ? cached->ipNodeNum : 0;
  if (detType == 0 || detType == 1) {
    uint16_t rndCfg = (uint16_t)random(1000, 16000);
    int putCode = -1;
    if (savedNum == 0) {
      uint8_t reqB[3] = { 0x18, (uint8_t)((rndCfg & 0x7F) | 0x80), (uint8_t)((rndCfg >> 7) & 0x7F) };
      if (http.begin("http://" + ip + "/api/v1/toradio")) {
        http.addHeader("Content-Type", "application/x-protobuf");
        putCode = http.PUT(reqB, 3); http.end();
        pLog += "[" + String(millis() - stMs) + "ms] PUT toradio (want_config) -> HTTP " + String(putCode) + "\n";
      }
    } else {
      putCode = 200;
    }
    if (putCode > 0 && putCode < 400) {
      if (savedNum == 0) delay(350);
      detType = 1; detEng = "Meshtastic Protobuf"; detPath = "/api/v1/fromradio";
      uint32_t myNum = savedNum; bool cfgDone = (savedNum != 0); int emptyWait = 0; std::vector<uint8_t> buf(16384);
      HTTPClient httpGet; httpGet.setConnectTimeout(2200); httpGet.setTimeout(3000);
      auto drainMesh = [&](int maxSteps) {
        for (int step = 0; step < maxSteps; step++) {
          if (!httpGet.begin("http://" + ip + "/api/v1/fromradio?all=true")) break;
          int code = httpGet.GET();
          if (code != 200) { httpGet.end(); break; }
          int totSz = httpGet.getSize();
          WiFiClient *st = httpGet.getStreamPtr();
          size_t rLen = 0; unsigned long lastRx = millis();
          while ((totSz > 0 ? (int)rLen < totSz : (httpGet.connected() || st->available())) && rLen < buf.size()) {
            int av = st->available();
            if (av > 0) { rLen += st->readBytes(buf.data() + rLen, min((size_t)av, buf.size() - rLen)); lastRx = millis(); }
            else { if (millis() - lastRx > 1500UL) break; delay(4); }
          }
          httpGet.end();
          if (rLen == 0) {
            if (cfgDone) break;
            if (++emptyWait >= 18) break;
            delay(250);
            continue;
          }
          emptyWait = 0;
          size_t i = 0;
          auto rdF = [&](size_t &ix) -> float { float v = 0; if (ix + 4 <= rLen) { memcpy(&v, &buf[ix], 4); ix += 4; } return v; };
          while (i < rLen) {
            uint32_t tag = pbReadVarint(buf.data(), rLen, i), f = tag >> 3, w = tag & 7;
            if (w == 0) { uint32_t v = pbReadVarint(buf.data(), rLen, i); if (f == 7 && v == rndCfg) cfgDone = true; }
            else if (w == 2) {
              uint32_t l = pbReadVarint(buf.data(), rLen, i); size_t endSub = min(rLen, i + (size_t)l);
              if (f == 3) { while (i < endSub) { uint32_t mt = pbReadVarint(buf.data(), endSub, i), mw = mt & 7; if (mw == 0) { uint32_t v = pbReadVarint(buf.data(), endSub, i); if ((mt >> 3) == 1) myNum = v; } else if (mw == 2) i += pbReadVarint(buf.data(), endSub, i); else if (mw == 5) i += 4; else break; } }
              else if (f == 4) {
                uint32_t nNum = 0; String nSn = "", nLn = ""; int nBat = -1; float nBv = 0, nT = NAN, nH = NAN, nP = NAN;
                while (i < endSub) {
                  uint32_t st = pbReadVarint(buf.data(), endSub, i), sf = st >> 3, sw = st & 7;
                  if (sw == 0) { uint32_t v = pbReadVarint(buf.data(), endSub, i); if (sf == 1) { nNum = v; if (myNum != 0 && nNum != myNum) { i = endSub; break; } } }
                  else if (sw == 2) {
                    uint32_t sl = pbReadVarint(buf.data(), endSub, i); size_t eS = min(endSub, i + (size_t)sl);
                    if (sf == 2 && fullProbe) { while (i < eS) { uint32_t ut = pbReadVarint(buf.data(), eS, i), uf = ut >> 3, uw = ut & 7; if (uw == 2) { uint32_t ul = pbReadVarint(buf.data(), eS, i); size_t eU = min(eS, i + (size_t)ul); if (uf == 2) while (i < eU) nLn += (char)buf[i++]; else if (uf == 3) while (i < eU) nSn += (char)buf[i++]; else i = eU; } else if (uw == 0) { uint32_t uv = pbReadVarint(buf.data(), eS, i); if (uf == 5) hwM = (uint8_t)uv; } else if (uw == 5) i += 4; else break; } }
                    else if (sf == 6) { while (i < eS) { uint32_t dt = pbReadVarint(buf.data(), eS, i), df = dt >> 3, dw = dt & 7; if (dw == 0 && df == 1) nBat = (int)pbReadVarint(buf.data(), eS, i); else if (dw == 5 && df == 2) nBv = rdF(i); else if (dw == 0) pbReadVarint(buf.data(), eS, i); else if (dw == 5) i += 4; else i = eS; } }
                    else if (sf == 7) { while (i < eS) { uint32_t et = pbReadVarint(buf.data(), eS, i), ef = et >> 3, ew = et & 7; if (ew == 5) { float fv = rdF(i); if (ef == 1) nT = fv; else if (ef == 2) nH = fv; else if (ef == 3) nP = (fv > 300.0f) ? (fv * 0.750062f) : fv; else if (ef == 11) lV = fv; else if (ef == 12) wV = fv; } else if (ew == 0) pbReadVarint(buf.data(), eS, i); else if (ew == 2) i += pbReadVarint(buf.data(), eS, i); else i = eS; } }
                    else i = eS;
                  } else if (sw == 5) i += 4; else break;
                }
                if (nNum != 0 && (myNum == 0 || nNum == myNum)) { if (nSn.length()) sn = nSn; if (nLn.length()) ln = nLn; if (nBat >= 0) batV = nBat; if (nBv > 0.1f) bvV = nBv; if (!isnan(nT)) tV = nT; if (!isnan(nH)) hV = nH; if (!isnan(nP)) pV = nP; }
              } else if (f == 2) {
                uint32_t fromN = 0, port = 0;
                while (i < endSub) {
                  uint32_t pt = pbReadVarint(buf.data(), endSub, i), pf = pt >> 3, pw = pt & 7;
                  if (pw == 5 && i + 4 <= endSub) { uint32_t v; memcpy(&v, &buf[i], 4); i += 4; if (pf == 1) { fromN = v; if (myNum != 0 && fromN != myNum) { i = endSub; break; } } }
                  else if (pw == 2 && pf == 4) {
                    uint32_t dl = pbReadVarint(buf.data(), endSub, i); size_t eD = min(endSub, i + (size_t)dl);
                    while (i < eD) {
                      uint32_t dt = pbReadVarint(buf.data(), eD, i), df = dt >> 3, dw = dt & 7;
                      if (dw == 0 && df == 1) port = pbReadVarint(buf.data(), eD, i);
                      else if (dw == 2 && df == 2 && port == 67) {
                        uint32_t pl = pbReadVarint(buf.data(), eD, i); size_t eP = min(eD, i + (size_t)pl);
                        while (i < eP) {
                          uint32_t tt = pbReadVarint(buf.data(), eP, i), tf = tt >> 3, tw = tt & 7;
                          if (tw == 2 && tf == 2) { uint32_t sl = pbReadVarint(buf.data(), eP, i); size_t eS = min(eP, i + (size_t)sl); while (i < eS) { uint32_t xt = pbReadVarint(buf.data(), eS, i), xw = xt & 7; if (xw == 0 && (xt >> 3) == 1) batV = (int)pbReadVarint(buf.data(), eS, i); else if (xw == 5 && (xt >> 3) == 2) bvV = rdF(i); else if (xw == 0) pbReadVarint(buf.data(), eS, i); else if (xw == 5) i += 4; else i = eS; } }
                          else if (tw == 2 && tf == 3) { uint32_t sl = pbReadVarint(buf.data(), eP, i); size_t eS = min(eP, i + (size_t)sl); while (i < eS) { uint32_t xt = pbReadVarint(buf.data(), eS, i), xf = xt >> 3, xw = xt & 7; if (xw == 5) { float fv = rdF(i); if (xf == 1) tV = fv; else if (xf == 2) hV = fv; else if (xf == 3) pV = fv * 0.750062f; else if (xf == 11) lV = fv; else if (xf == 12) wV = fv; } else if (xw == 0) pbReadVarint(buf.data(), eS, i); else i = eS; } }
                          else if (tw == 2 && tf == 4) { uint32_t sl = pbReadVarint(buf.data(), eP, i); size_t eS = min(eP, i + (size_t)sl); while (i < eS) { uint32_t xt = pbReadVarint(buf.data(), eS, i), xf = xt >> 3, xw = xt & 7; if (xw == 0) { uint32_t iv = pbReadVarint(buf.data(), eS, i); if (xf == 2) pm25V = (int)iv; else if (xf == 10) co2V = (int)iv; } else if (xw == 5) i += 4; else i = eS; } }
                          else if (tw == 0) pbReadVarint(buf.data(), eP, i); else if (tw == 5) i += 4; else i = eP;
                        }
                      } else if (dw == 0) pbReadVarint(buf.data(), eD, i); else if (dw == 5) i += 4; else if (dw == 2) i += pbReadVarint(buf.data(), eD, i); else break;
                    }
                  } else if (pw == 0) pbReadVarint(buf.data(), endSub, i); else if (pw == 5) i += 4; else if (pw == 2) i += pbReadVarint(buf.data(), endSub, i); else break;
                }
              } else i = endSub;
            } else if (w == 0) pbReadVarint(buf.data(), rLen, i); else if (w == 5) i += 4; else if (w == 1) i += 8; else break;
          }
          pLog += "[" + String(millis() - stMs) + "ms] шаг " + String(step + 1) + ": " + String(rLen) + "B eot=" + String(cfgDone ? 1 : 0) + "\n";
        }
      };
      if (savedNum == 0) drainMesh(650);
      if (myNum != 0) {
        char idB[16]; snprintf(idB, sizeof(idB), "!%08x", myNum); nId = String(idB);
        if (isnan(tV) && isnan(hV) && isnan(pV)) {
          auto sendTelReq = [&](uint8_t subTag) {
            uint32_t reqId = (uint32_t)random(100000, 99999999);
            uint8_t pkt[48]; int pp = 0;
            pkt[pp++] = 0x15; memcpy(&pkt[pp], &myNum, 4); pp += 4;
            uint8_t dat[16]; int dp = 0;
            dat[dp++] = 0x08; dat[dp++] = 67;
            dat[dp++] = 0x12; dat[dp++] = 2; dat[dp++] = subTag; dat[dp++] = 0x00;
            dat[dp++] = 0x18; dat[dp++] = 0x01;
            pkt[pp++] = 0x22; pkt[pp++] = dp; memcpy(&pkt[pp], dat, dp); pp += dp;
            pkt[pp++] = 0x35; memcpy(&pkt[pp], &reqId, 4); pp += 4;
            uint8_t toR[56]; int tp = 0;
            toR[tp++] = 0x0A; toR[tp++] = pp; memcpy(&toR[tp], pkt, pp); tp += pp;
            if (http.begin("http://" + ip + "/api/v1/toradio")) {
              http.addHeader("Content-Type", "application/x-protobuf");
              int tc = http.PUT(toR, tp); http.end();
              pLog += "[" + String(millis() - stMs) + "ms] PUT toradio (to=" + nId + " port=67 tag=0x" + String(subTag, HEX) + ") -> HTTP " + String(tc) + "\n";
            }
          };
          sendTelReq(0x1A);
          for (int wTry = 0; wTry < 4; wTry++) {
            delay(450);
            cfgDone = true; emptyWait = 0;
            drainMesh(12);
            if (!isnan(tV) || !isnan(hV) || !isnan(pV)) break;
          }
          if (co2V < 0 && pm25V < 0) { sendTelReq(0x22); delay(550); drainMesh(8); }
        }
      }
    }
  }

  auto findJNum = [](const String &js, const char* key) -> float {
    String k = "\"" + String(key) + "\":"; int i = js.indexOf(k); if (i < 0) return NAN;
    i += k.length(); while (i < (int)js.length() && (js[i] == ' ' || js[i] == '"')) i++;
    if (i >= (int)js.length() || (!isdigit(js[i]) && js[i] != '-' && js[i] != '.')) return NAN;
    return atof(js.substring(i, i + 16).c_str());
  };
  auto findJStr = [](const String &js, const char* key) -> String {
    String k = "\"" + String(key) + "\":\""; int i = js.indexOf(k); if (i < 0) return "";
    i += k.length(); int e = js.indexOf("\"", i); return (e > i) ? js.substring(i, e) : "";
  };
  if (detType == 0 || detType >= 2) {
    const char* paths[6] = { detPath.length() > 0 ? detPath.c_str() : "/json/report", "/api/state", "/json", "/cm?cmnd=Status%2010", "/status", "/sensors" };
    const char* cKeys[2] = { "Content-Type", "Server" };
    for (int jp = 0; jp < (fullProbe ? 6 : 1); jp++) {
      if (!http.begin("http://" + ip + String(paths[jp]))) continue;
      http.collectHeaders(cKeys, 2);
      int jc = http.GET();
      String ct = http.header("Content-Type"), srv = http.header("Server"); ct.toLowerCase();
      if (jc == 200) {
        String jb = http.getString(); http.end();
        if (ct.indexOf("json") >= 0 || (jb.length() > 2 && jb[0] == '{')) {
          float jt = findJNum(jb, "ht"); if (isnan(jt)) jt = findJNum(jb, "t"); if (isnan(jt)) jt = findJNum(jb, "temp"); if (isnan(jt)) jt = findJNum(jb, "temperature");
          float jh = findJNum(jb, "hh"); if (isnan(jh)) jh = findJNum(jb, "h"); if (isnan(jh)) jh = findJNum(jb, "hum"); if (isnan(jh)) jh = findJNum(jb, "humidity");
          float jpr = findJNum(jb, "hp"); if (isnan(jpr)) jpr = findJNum(jb, "p"); if (isnan(jpr)) jpr = findJNum(jb, "press"); if (isnan(jpr)) jpr = findJNum(jb, "pressure");
          if (!isnan(jpr) && jpr > 850.0f) jpr *= 0.750062f;
          float jl = findJNum(jb, "hl"); if (isnan(jl)) jl = findJNum(jb, "lux"); if (isnan(jl)) jl = findJNum(jb, "illuminance");
          float jw = findJNum(jb, "hw"); if (isnan(jw)) jw = findJNum(jb, "wind");
          int jbat = (int)findJNum(jb, "bat"); if (jbat <= 0 && jb.indexOf("\"bat\":") < 0) jbat = -1;
          if (!isnan(jt) || !isnan(jh) || !isnan(jpr) || !isnan(jl) || !isnan(jw)) {
            tV = jt; hV = jh; pV = jpr; lV = jl; wV = jw; batV = jbat;
            detType = 2; detPath = String(paths[jp]);
            detEng = (jb.indexOf("StatusSNS") >= 0) ? "Tasmota JSON" : ((srv.indexOf("ESPHome") >= 0) ? "ESPHome REST" : ("JSON REST (" + detPath + ")"));
            if (ln.length() == 0) ln = findJStr(jb, "ln"); if (ln.length() == 0) ln = findJStr(jb, "DeviceName");
            if (sn.length() == 0) sn = findJStr(jb, "sn");
            pLog += "[" + String(millis() - stMs) + "ms] " + detEng + " OK\n";
            break;
          }
        }
      } else { http.end(); if (jc == -1) break; }
    }
  }
  if (detType == 0) return "{\"ok\":0,\"err\":\"Узел " + jsonEsc(ip) + " не ответил ни по одному протоколу\",\"log\":\"" + jsonEsc(pLog) + "\"}";
  String curMacNow = lookupArpMac(ip);
  if (curMacNow.length() > 0) curMac = curMacNow;
  if (sn.length() == 0) sn = ip.substring(ip.length() > 4 ? ip.length() - 4 : 0);
  if (ln.length() == 0) ln = "IP " + ip;
  if (applyToDb) {
    prefs.begin("mesh_nodes", true);
    String keepSn = prefs.getString(nvsNodeKey("sn_", ip).c_str(), "");
    String keepAl = prefs.getString(nvsNodeKey("al_", ip).c_str(), "");
    uint8_t keepRl = prefs.getUChar(nvsNodeKey("rl_", ip).c_str(), 0);
    prefs.end();
    bool prevSel = false;
    for (const auto &ex : state.loraNodes) if (ex.id == ip) { prevSel = ex.selectedForScreen; break; }
    if (nId == ip && cached != nullptr && cached->ipNodeNum != 0) {
      char idB[16]; snprintf(idB, sizeof(idB), "!%08x", cached->ipNodeNum); nId = String(idB);
    }
    if (nId.startsWith("!") && isnan(tV) && isnan(hV) && isnan(pV)) {
      for (const auto &rf : state.loraNodes) {
        if (rf.id == nId && (!isnan(rf.temp) || !isnan(rf.hum) || !isnan(rf.press))) {
          tV = rf.temp; hV = rf.hum; pV = rf.press; lV = rf.light; wV = rf.wind;
          if (batV < 0 && rf.batPct >= 0) batV = rf.batPct;
          break;
        }
      }
    }

    String useSn = (keepSn.length() > 0) ? keepSn : ((cached && cached->shortName.length() > 0) ? cached->shortName : sn);
    upsertLoraNode(ip, useSn, "IP", tV, hV, pV, 0, 0.0f, keepAl.length() > 0 ? keepAl : ln, false, wV, lV, NAN);
    for (auto &n : state.loraNodes) {
      if (n.id == ip) {
        n.via = "IP";
        n.isImported = false;
        n.selectedForScreen = prevSel;
        n.lastSeen = millis();
        if (nId.startsWith("!") && nId.length() >= 8) n.ipNodeNum = (uint32_t)strtoul(nId.substring(1).c_str(), nullptr, 16);
        if (co2V >= 0) n.co2 = co2V;
        if (pm25V >= 0) n.pm25 = pm25V;
        time_t aLoc = getActiveLocalTime();
        if (aLoc > 1700000000L) n.lastSeenEpoch = (uint32_t)(aLoc - cfg.gmtOffsetSec);
        if (useSn.length() > 0) n.shortName = utf8Trunc4(useSn);
        if (keepAl.length() > 0) { n.aliasName = keepAl; n.longName = keepAl; }
        n.role = (keepRl > 0) ? keepRl : 6;
        n.ipProtoType = detType; n.lastIpPollMs = millis();

        strlcpy(n.ipEngineName, detEng.c_str(), sizeof(n.ipEngineName));
        strlcpy(n.ipEndpoint, detPath.c_str(), sizeof(n.ipEndpoint));
        strlcpy(n.ipNetName, ln.c_str(), sizeof(n.ipNetName));
        if (curMac.length() > 0) strlcpy(n.ipMac, curMac.c_str(), sizeof(n.ipMac));
        if (n.note.length() == 0 || n.note.endsWith("с") || n.note.endsWith("м")) n.note = String(minV) + "м";
        if (batV >= 0) n.batPct = batV; if (bvV > 0.1f) n.batVolts = bvV;
        if (hwM > 0) n.hwModel = hwM;
        break;
      }
    }
    saveNodeDb(true);
  }
  String th = "";
  if (!isnan(tV)) th += "T:" + fmtTemp(tV) + " ";
  if (!isnan(hV)) th += "H:" + String(hV, 0) + "% ";
  if (!isnan(pV)) th += "P:" + String((int)pV) + " ";
  if (batV > 100) th += "B:Сеть⚡"; else if (batV >= 0) th += "B:" + String(batV) + "%";
  if (th.length() == 0) th = "Профиль получен (датчиков нет)";
  String jOut = "{\"ok\":1,\"proto\":\"" + jsonEsc(detEng) + "\",\"id\":\"" + jsonEsc(nId) + "\",\"mac\":\"" + jsonEsc(curMac) + "\",\"sn\":\"" + jsonEsc(sn) + "\",\"ln\":\"" + jsonEsc(ln) + "\",\"th\":\"" + jsonEsc(th) + "\",\"bat\":" + String(batV);
  if (!isnan(tV)) jOut += ",\"t\":" + String(tV, 1);
  if (!isnan(hV)) jOut += ",\"h\":" + String(hV, 0);
  if (!isnan(pV)) jOut += ",\"p\":" + String(pV, 0);
  return jOut + ",\"log\":\"" + jsonEsc(pLog) + "\"}";
}

const char BLE_PULT_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="ru"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Mesh + NTP + AI Station (BLE Full)</title><style>
body{font-family:sans-serif;background:#0f172a;color:#e2e8f0;margin:0;padding:12px}h2{margin:0;color:#38bdf8;font-size:18px;display:flex;align-items:center;gap:6px;flex-wrap:wrap}
.badge{background:#1e293b;border:1px solid #38bdf8;color:#7dd3fc;font-size:11px;padding:2px 6px;border-radius:4px;font-family:monospace}
.tabs{display:flex;flex-wrap:wrap;gap:5px;margin:10px 0}.tab{background:#1e293b;border:1px solid #334155;color:#cbd5e1;padding:6px 10px;border-radius:5px;cursor:pointer;font-size:12px}
.tab.active{background:#0284c7;color:#fff;border-color:#38bdf8;font-weight:600}.panel{display:none;background:#1e293b;border:1px solid #334155;border-radius:7px;padding:10px}.panel.active{display:block}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:8px}.card{background:#0f172a;border:1px solid #334155;border-radius:6px;padding:9px}
.card h4{margin:0 0 6px;color:#7dd3fc;font-size:13px;border-bottom:1px solid #1e293b;padding-bottom:3px}
input,select{width:100%;box-sizing:border-box;background:#1e293b;border:1px solid #475569;color:#f8fafc;padding:5px;border-radius:4px;margin-top:3px;font-size:12px}
.chk{display:flex;align-items:center;margin-top:5px;font-size:12px;gap:5px}.chk input{width:15px;height:15px;margin:0}
button{background:#0284c7;color:#fff;border:none;padding:6px 10px;border-radius:5px;cursor:pointer;font-size:12px;font-weight:600;margin:4px 3px 0 0}
button.sec{background:#334155}button.warn{background:#d97706}button.ok{background:#059669}.hw-dim{opacity:.55}
.box{height:160px;overflow-y:auto;background:#0f172a;border:1px solid #334155;padding:7px;border-radius:5px;font-size:12px;margin-bottom:6px}
table{width:100%;border-collapse:collapse;font-size:11.5px}th,td{border-bottom:1px solid #334155;padding:4px;text-align:left}
</style></head><body>
<div style="display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:6px">
<h2>Mesh + NTP + AI Station <span id="chip_badge" class="badge">[BLE Оффлайн]</span></h2>
<div><button id="btn_ble_conn" class="ok" onclick="bleConnect()">🔵 Подключить BLE</button>
<button class="sec" onclick="bleSaveAll(false)">⚡ Применить</button><button class="sec" onclick="bleSaveAll(true)">💾 Ребут</button></div></div>
<div class="tabs"><button class="tab active" onclick="showTab(0)">Обзор/Чат</button><button class="tab" onclick="showTab(1)">Мешка/MQTT</button>
<button class="tab" onclick="showTab(2)">Датчики/GPS</button><button class="tab" onclick="showTab(3)">Экраны</button>
<button class="tab" onclick="showTab(4)">Реле/LED/5кн</button><button class="tab" onclick="showTab(5)">Logs</button><button class="tab" onclick="showTab(6)">ИИ/Сеть/Звук</button></div>
<div class="panel active" id="p0"><div class="grid">
<div class="card"><h4>Время и GPS</h4><div>ESP: <b id="st_esp_t">--:--:--</b></div><div style="font-size:11.5px;color:#94a3b8">Спутн: <b id="st_sats">0</b> | Точн: <b id="st_acc">--</b></div></div>
<div class="card"><h4>Погода и LoRa</h4><div>Дом: <b id="st_in">--</b></div><div>Сеть: <b id="st_out">--</b></div><div style="font-size:11.5px;color:#38bdf8">RX/TX: <b id="st_lcnt">0/0</b></div></div>
<div class="card"><h4>Действия</h4><button class="ok" onclick="bleSend('scan')">Поиск нод</button><button class="sec" onclick="bleSend('next')">Слайд</button><button class="warn" onclick="bleSend('wake')">Джарвис</button><button class="sec" onclick="bleSend('r1')">Реле 1</button><button class="sec" onclick="bleSend('r2')">Реле 2</button></div></div>
<div class="grid" style="margin-top:8px"><div class="card"><h4>Чат</h4><div class="box" id="chat_box"></div>
<div style="display:flex;gap:4px"><select id="chat_to" style="width:120px"><option value="broadcast">Общий</option></select><input id="chat_in" placeholder="Текст..."><button onclick="sendBleChat('lora')">Эфир</button><button class="ok" onclick="sendBleChat('ai')">ИИ</button></div></div>
<div class="card"><h4>Ноды</h4><table><thead><tr><th>Имя</th><th>ID</th><th>Канал</th><th>Данные</th><th>RSSI</th></tr></thead><tbody id="nodes_tbl"></tbody></table></div></div></div>
<div class="panel" id="p1"><div class="grid">
<div class="card"><h4>Узел LoRa</h4><div style="display:flex;gap:4px"><input id="nodeShortName" maxlength="4" style="width:65px" placeholder="684c"><input id="nodeLongName" placeholder="Длинное имя"></div>
<select id="loraRole"><option value="0">CLIENT</option><option value="1">CLIENT_MUTE</option><option value="2">ROUTER</option><option value="5">TRACKER</option><option value="6">SENSOR</option><option value="8">CLIENT_HIDDEN</option><option value="12">CLIENT_BASE</option></select>
<div style="display:flex;gap:4px"><input id="loraChanName" placeholder="LongFast"><input id="loraChanPsk" placeholder="AQ=="></div>
<label class="chk"><input type="checkbox" id="loraEnabled"> LoRa ВКЛ</label><label class="chk"><input type="checkbox" id="loraTxEnabled"> TX ВКЛ</label>
<div style="display:grid;grid-template-columns:1.2fr 1fr 1fr;gap:4px"><input type="number" step="0.001" id="loraFreq" placeholder="869.075"><input type="number" id="loraChanNum" placeholder="0"><input type="number" id="loraTxPower" placeholder="20"></div>
<div style="display:grid;grid-template-columns:repeat(4,1fr);gap:3px"><input type="number" id="loraCsPin" placeholder="CS"><input type="number" id="loraDio1Pin" placeholder="DIO1"><input type="number" id="loraRstPin" placeholder="RST"><input type="number" id="loraBusyPin" placeholder="BUSY"><input type="number" id="loraSckPin" placeholder="SCK"><input type="number" id="loraMisoPin" placeholder="MISO"><input type="number" id="loraMosiPin" placeholder="MOSI"><input type="number" id="loraVextPin" placeholder="VEXT"></div></div>
<div class="card" id="card_mqtt"><h4>MQTT</h4><label class="chk"><input type="checkbox" id="mqttEnabled"> MQTT ВКЛ</label><label class="chk"><input type="checkbox" id="mqttBridgeLora"> Мост LoRa↔MQTT</label>
<div style="display:grid;grid-template-columns:1.5fr 60px;gap:4px"><input id="mqttServer" placeholder="mqtt.onemesh.ru"><input type="number" id="mqttPort" placeholder="1883"></div>
<input id="mqttTopic" placeholder="msh/RU/#"><div style="display:flex;gap:4px"><input id="mqttUser" placeholder="Логин"><input id="mqttPass" placeholder="Пароль"></div></div></div></div>
<div class="panel" id="p2"><div class="grid">
<div class="card"><h4>Датчики I2C</h4><div style="display:flex;gap:4px"><input type="number" id="sensorSdaPin" placeholder="SDA"><input type="number" id="sensorSclPin" placeholder="SCL"></div>
<div style="display:flex;gap:4px"><select id="sensorBaroModel"><option value="0">Баро: Выкл</option><option value="1">BME280</option><option value="2">BMP280</option></select><select id="sensorHumModel"><option value="0">Влаж: Выкл</option><option value="1">AHT10</option><option value="2">AHT20</option><option value="3">SHT31</option></select></div></div>
<div class="card"><h4>GPS</h4><label class="chk"><input type="checkbox" id="gpsEnabled"> GPS ВКЛ</label>
<div style="display:grid;grid-template-columns:repeat(3,1fr);gap:4px"><input type="number" id="gpsPwrPin" placeholder="PWR"><input type="number" id="gpsRxPin" placeholder="RX"><input type="number" id="gpsTxPin" placeholder="TX"></div>
<div style="display:flex;gap:4px"><input type="number" step="0.00001" id="fixedLat" placeholder="Lat"><input type="number" step="0.00001" id="fixedLon" placeholder="Lon"></div></div></div></div>
<div class="panel" id="p3"><div class="grid"><div class="card"><h4>Экраны и Кадрирование</h4>
<label class="chk"><input type="checkbox" id="internalOledEnabled"> OLED ВКЛ</label><label class="chk"><input type="checkbox" id="invertDisplay"> Инверсия</label>
<input type="range" min="5" max="255" id="internalOledBrightness" oninput="bleSend('br '+this.value)">
<div style="display:grid;grid-template-columns:repeat(4,1fr);gap:3px"><input type="number" id="tftCropX" placeholder="X"><input type="number" id="tftCropY" placeholder="Y"><input type="number" id="tftCropW" placeholder="Ш"><input type="number" id="tftCropH" placeholder="В"></div>
<label class="chk"><input type="checkbox" id="manualCarousel"> Ручной режим (Р)</label></div></div></div>
<div class="panel" id="p4"><div class="grid"><div class="card"><h4>5 кнопок (ТВ/монитор) и Расширители</h4>
<label class="chk"><input type="checkbox" id="btn5Mode"> Режим 5 кнопок ВКЛ</label>
<div style="display:grid;grid-template-columns:repeat(3,1fr);gap:3px"><input type="number" id="btnPin" placeholder="PRG"><input type="number" id="prgExtPin" placeholder="Дубль PRG"><input type="number" id="launcherBtnPin" placeholder="Launch"></div>
<div style="display:grid;grid-template-columns:repeat(3,1fr);gap:3px"><input type="number" id="menuBtnPin" placeholder="Menu"><input type="number" id="upBtnPin" placeholder="Up (+)"><input type="number" id="downBtnPin" placeholder="Down (-)"></div>
<label class="chk"><input type="checkbox" id="pca9685Enabled"> PCA9685 (100..115)</label><label class="chk"><input type="checkbox" id="mcp23017Enabled"> MCP23017 (200..215)</label></div></div></div>
<div class="panel" id="p5"><div class="card"><h4>Журнал (Logs) <button class="warn" onclick="bleLogs={};renderLogs();bleSend('clrlog')">Очистить</button></h4><div class="box" id="logs_box" style="height:220px;font-family:monospace;font-size:11px"></div></div></div>
<div class="panel" id="p6"><div class="grid"><div class="card"><h4>I2S и 4 канала громкости</h4>
<div style="display:grid;grid-template-columns:repeat(3,1fr);gap:3px"><input type="number" id="i2sBclkPin" placeholder="BCLK"><input type="number" id="i2sLrcPin" placeholder="LRC"><input type="number" id="i2sDinPin" placeholder="DIN"></div>
<div style="display:grid;grid-template-columns:1fr 1fr;gap:4px"><div><small>Будильник%</small><input type="number" id="volAlarmPct"></div><div><small>Система%</small><input type="number" id="volSysPct"></div><div><small>Джарвис%</small><input type="number" id="volAiPct"></div><div><small>Музыка%</small><input type="number" id="volMusicPct"></div></div></div>
<div class="card" id="card_wifi"><h4>Сеть Wi-Fi и ИИ ПК</h4><select id="radio24Mode"><option value="0">0 - Wi-Fi</option><option value="1">1 - BLE</option><option value="2">2 - ВЫКЛ</option></select>
<div style="display:flex;gap:4px"><input id="wifiSsid" placeholder="SSID"><input id="wifiPass" type="password" placeholder="Пароль"></div>
<div class="chk"><input type="checkbox" id="aiGatewayEnabled"> ИИ ПК ВКЛ</div><div style="display:flex;gap:4px"><input id="pcHostIp" placeholder="IP ПК"><input id="aiName" placeholder="Джарвис"></div></div></div></div>
<script>
const bleFields=['nodeShortName','nodeLongName','loraRole','loraChanName','loraChanPsk','loraEnabled','loraTxEnabled','loraFreq','loraChanNum','loraTxPower','loraCsPin','loraDio1Pin','loraRstPin','loraBusyPin','loraSckPin','loraMisoPin','loraMosiPin','loraVextPin','mqttEnabled','mqttBridgeLora','mqttServer','mqttPort','mqttTopic','mqttUser','mqttPass','sensorSdaPin','sensorSclPin','sensorBaroModel','sensorHumModel','gpsEnabled','gpsPwrPin','gpsRxPin','gpsTxPin','fixedLat','fixedLon','internalOledEnabled','invertDisplay','internalOledBrightness','tftCropX','tftCropY','tftCropW','tftCropH','manualCarousel','btn5Mode','btnPin','prgExtPin','launcherBtnPin','menuBtnPin','upBtnPin','downBtnPin','pca9685Enabled','mcp23017Enabled','i2sBclkPin','i2sLrcPin','i2sDinPin','volAlarmPct','volSysPct','volAiPct','volMusicPct','radio24Mode','wifiSsid','wifiPass','aiGatewayEnabled','pcHostIp','aiName'];
let bleRx=null,bleTx=null,bleBuf='',cfgChunks={},bleNodes={},bleChat={},bleLogs={};
function showTab(n){document.querySelectorAll('.tab').forEach((t,i)=>t.classList.toggle('active',i===n));document.querySelectorAll('.panel').forEach((p,i)=>p.classList.toggle('active',i===n));}
async function bleConnect(){const d=await navigator.bluetooth.requestDevice({filters:[{services:['6e400001-b5a3-f393-e0a9-e50e24dcca9e']}]}),s=await d.gatt.connect(),v=await s.getPrimaryService('6e400001-b5a3-f393-e0a9-e50e24dcca9e');bleRx=await v.getCharacteristic('6e400002-b5a3-f393-e0a9-e50e24dcca9e');bleTx=await v.getCharacteristic('6e400003-b5a3-f393-e0a9-e50e24dcca9e');await bleTx.startNotifications();bleTx.addEventListener('characteristicvaluechanged',e=>{bleBuf+=new TextDecoder().decode(e.target.value);let n;while((n=bleBuf.indexOf('\n'))>=0){onBleLine(bleBuf.slice(0,n));bleBuf=bleBuf.slice(n+1);}});document.getElementById('btn_ble_conn').innerText='🟢 Подключён';await bleSend('get_cfg');}
async function bleSend(c){if(!bleRx)return;const enc=new TextEncoder().encode(c+'\n');for(let i=0;i<enc.length;i+=160){await bleRx.writeValueWithoutResponse(enc.slice(i,i+160));await new Promise(r=>setTimeout(r,15));}}
async function bleSaveAll(reb){if(!bleRx)return;const o={};bleFields.forEach(k=>{const e=document.getElementById(k);if(e)o[k]=(e.type==='checkbox')?(e.checked?1:0):e.value;});const raw=JSON.stringify(o);for(let i=0;i<raw.length;i+=140)await bleSend('cfg_set '+raw.slice(i,i+140));await bleSend('cfg_save '+(reb?'1':'0'));alert(reb?'Сохранено! Ребут...':'Применено!');}
function sendBleChat(m){const i=document.getElementById('chat_in'),t=i.value.trim(),to=document.getElementById('chat_to').value;if(!t)return;i.value='';bleSend(m==='ai'?('ai '+t):(to==='broadcast'?('chat '+t):('dm '+to+' '+t)));}
function renderLogs(){const b=document.getElementById('logs_box');b.innerHTML=Object.keys(bleLogs).sort((a,b)=>a-b).map(k=>`<div>${bleLogs[k]}</div>`).join('');b.scrollTop=b.scrollHeight;}
function onBleLine(s){try{const d=JSON.parse(s);if(d.tp==='st'){document.getElementById('st_esp_t').innerText=d.t||'--';document.getElementById('st_sats').innerText=d.sat||0;document.getElementById('st_acc').innerText=d.acc||'--';document.getElementById('st_in').innerText=d.in||'--';document.getElementById('st_out').innerText=d.out||'--';document.getElementById('st_lcnt').innerText=(d.lrx||0)+'/'+(d.ltx||0);if(d.chip){document.getElementById('chip_badge').innerText='['+d.chip+']';if(d.wfHw===0)document.getElementById('card_wifi').classList.add('hw-dim');}}else if(d.tp==='cfg'){cfgChunks[d.p]=d.d;if(Object.keys(cfgChunks).length>=d.n){let f='';for(let i=1;i<=d.n;i++)f+=(cfgChunks[i]||'');cfgChunks={};const c=JSON.parse(f);bleFields.forEach(k=>{const e=document.getElementById(k);if(e&&c[k]!==undefined){if(e.type==='checkbox')e.checked=!!c[k];else e.value=c[k];}});if(c.chip)document.getElementById('chip_badge').innerText='['+c.chip+']';}}else if(d.tp==='nd'){bleNodes[d.id]=d;const a=Object.values(bleNodes);document.getElementById('nodes_tbl').innerHTML=a.map(x=>`<tr><td><b>${x.nm}</b></td><td>${x.id}</td><td>${x.v}</td><td>${x.t}/${x.h}</td><td>${x.rs}</td></tr>`).join('');const sel=document.getElementById('chat_to'),v=sel.value;sel.innerHTML='<option value="broadcast">Общий</option>'+a.map(x=>`<option value="${x.id}">ЛС: ${x.nm}</option>`).join('');if([...sel.options].some(o=>o.value===v))sel.value=v;}else if(d.tp==='ch'){bleChat[d.i]=d;const b=document.getElementById('chat_box');b.innerHTML=Object.keys(bleChat).sort((a,b)=>a-b).map(k=>`<div><b>[${bleChat[k].tm}] ${bleChat[k].s}:</b> ${bleChat[k].m}</div>`).join('');b.scrollTop=b.scrollHeight;}else if(d.tp==='lg'){bleLogs[d.i]=d.v;renderLogs();}}catch(e){}}
</script></body></html>
)rawliteral";

void registerConfigRoutes();
void registerExtraRoutes();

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
    server.send_P(200, "text/html; charset=utf-8", BLE_PULT_HTML);
  });
  registerConfigRoutes();
  registerExtraRoutes();
}

String bleCfgRxBuf = "";

String buildFullConfigJson() {
    String j = "{\"chip\":\"" + jsonEsc(state.chipModel) + "\",\"brd\":\"" + jsonEsc(getBoardModelLabel()) + "\",\"wfHw\":" + String(state.hasHwWifi ? 1 : 0) + ",\"blHw\":" + String(state.hasHwBle ? 1 : 0) + ",";
    j += "\"btn5Mode\":" + String(cfg.btn5Mode ? 1 : 0) + ",\"prgExtPin\":" + String(cfg.prgExtPin) + ",\"menuBtnPin\":" + String(cfg.menuBtnPin) + ",\"upBtnPin\":" + String(cfg.upBtnPin) + ",\"downBtnPin\":" + String(cfg.downBtnPin) + ",";
    j += "\"volAlarmPct\":" + String(cfg.volAlarmPct) + ",\"volSysPct\":" + String(cfg.volSysPct) + ",\"volAiPct\":" + String(cfg.volAiPct) + ",\"volMusicPct\":" + String(cfg.volMusicPct) + ",";
    j += "\"radio24Mode\":" + String(cfg.radio24Mode) + ",\"wifiTxPower\":" + String(cfg.wifiTxPower) + ",\"wifiLongRange\":" + String(cfg.wifiLongRange ? 1 : 0) + ",\"manualCarousel\":" + String(cfg.manualCarousel ? 1 : 0) + ",\"wifiSsid\":\"" + jsonEsc(cfg.wifiSsid) + "\",\"wifiPass\":\"" + jsonEsc(cfg.wifiPass) + "\",";

    j += "\"ntpPool\":\"" + jsonEsc(cfg.ntpPool) + "\",\"gmtOffsetSec\":" + String(cfg.gmtOffsetSec) + ",\"ntpServerEnabled\":" + String(cfg.ntpServerEnabled ? 1 : 0) + ",\"imperialUnits\":" + String(cfg.imperialUnits ? 1 : 0) + ",";
    j += "\"mascotEmotion\":" + String(cfg.mascotEmotion) + ",\"mascotPhrase\":\"" + jsonEsc(cfg.mascotPhrase) + "\",\"buzzerPin\":" + String(cfg.buzzerPin) + ",\"alarmEnabled\":" + String(cfg.alarmEnabled ? 1 : 0) + ",\"alarmHour\":" + String(cfg.alarmHour) + ",\"alarmMin\":" + String(cfg.alarmMin) + ",\"alarmDaysMask\":" + String(cfg.alarmDaysMask) + ",\"alarmText\":\"" + jsonEsc(cfg.alarmText) + "\",";
    j += "\"aiGatewayEnabled\":" + String(cfg.aiGatewayEnabled ? 1 : 0) + ",\"pcHostIp\":\"" + jsonEsc(cfg.pcHostIp) + "\",\"aiName\":\"" + jsonEsc(cfg.aiName) + "\",\"koboldPort\":" + String(cfg.koboldPort) + ",\"bridgePort\":" + String(cfg.bridgePort) + ",\"forwardLoraToVoice\":" + String(cfg.forwardLoraToVoice ? 1 : 0) + ",\"relay1Pin\":" + String(cfg.relay1Pin) + ",\"relay1Name\":\"" + jsonEsc(cfg.relay1Name) + "\",\"relay2Pin\":" + String(cfg.relay2Pin) + ",\"relay2Name\":\"" + jsonEsc(cfg.relay2Name) + "\",";
    j += "\"gpsEnabled\":" + String(cfg.gpsEnabled ? 1 : 0) + ",\"gpsPwrPin\":" + String(cfg.gpsPwrPin) + ",\"gpsRxPin\":" + String(cfg.gpsRxPin) + ",\"gpsTxPin\":" + String(cfg.gpsTxPin) + ",\"coordSource\":" + String(cfg.coordSource) + ",\"fixedLat\":" + String(cfg.fixedLat, 8) + ",\"fixedLon\":" + String(cfg.fixedLon, 8) + ",\"fixedAlt\":" + String((int)cfg.fixedAlt) + ",";
    String esJ = "[";
    for (int i = 0; i < 4; i++) { if (i > 0) esJ += ","; esJ += "{\"m\":" + String(cfg.extSens[i].model) + ",\"a\":\"" + jsonEsc(cfg.extSens[i].alias) + "\",\"z\":" + String(cfg.extSens[i].zone) + ",\"s\":" + String(cfg.extSens[i].onScreen ? 1 : 0) + ",\"l\":" + String(cfg.extSens[i].toLora ? 1 : 0) + "}"; }
    esJ += "]";
    j += "\"sensorBaroModel\":" + String(cfg.sensorBaroModel) + ",\"sensorHumModel\":" + String(cfg.sensorHumModel) + ",\"sensorLightModel\":" + String(cfg.sensorLightModel) + ",\"sensorLightPin\":" + String(cfg.sensorLightPin) + ",\"sensorWindModel\":" + String(cfg.sensorWindModel) + ",\"sensorWindPin\":" + String(cfg.sensorWindPin) + ",\"sensorLiqModel\":" + String(cfg.sensorLiqModel) + ",\"sensorLiqPin1\":" + String(cfg.sensorLiqPin1) + ",\"sensorLiqPin2\":" + String(cfg.sensorLiqPin2) + ",\"tankEmptyCm\":" + String(cfg.tankEmptyCm) + ",\"sensorDs18Pin\":" + String(cfg.sensorDs18Pin) + ",\"tempOffset\":" + String(cfg.tempOffset, 1) + ",\"sensorSdaPin\":" + String(cfg.sensorSdaPin) + ",\"sensorSclPin\":" + String(cfg.sensorSclPin) + ",\"extI2cSda\":" + String(cfg.extI2cSda) + ",\"extI2cScl\":" + String(cfg.extI2cScl) + ",\"extSens\":" + esJ + ",";
    j += "\"loraEnabled\":" + String(cfg.loraEnabled ? 1 : 0) + ",\"loraTxEnabled\":" + String(cfg.loraTxEnabled ? 1 : 0) + ",\"loraUseLdo\":" + String(cfg.loraUseLdo ? 1 : 0) + ",\"loraFreq\":" + String(cfg.loraFreq, 3) + ",\"loraFreqOffset\":" + String(cfg.loraFreqOffset, 1) + ",\"loraChanNum\":" + String(cfg.loraChanNum) + ",\"loraCustomModem\":" + String(cfg.loraCustomModem ? 1 : 0) + ",\"loraModemPreset\":" + String(cfg.loraModemPreset) + ",\"loraBw\":" + String((int)cfg.loraBw) + ",\"loraSf\":" + String(cfg.loraSf) + ",\"loraCr\":" + String(cfg.loraCr) + ",\"loraRole\":" + String(cfg.loraRole) + ",\"loraRebroadcast\":" + String(cfg.loraRebroadcast) + ",\"loraHopLimit\":" + String(cfg.loraHopLimit) + ",\"loraBeaconSec\":" + String(cfg.loraBeaconSec) + ",\"loraPosSec\":" + String(cfg.loraPosSec) + ",\"loraTelMin\":" + String(cfg.loraTelMin) + ",\"ipAutoPollEnabled\":" + String(cfg.ipAutoPollEnabled ? 1 : 0) + ",\"ipAutoPollMin\":" + String(cfg.ipAutoPollMin) + ",\"loraUnlicensed\":" + String(cfg.loraUnlicensed ? 1 : 0) + ",\"loraOkToMqtt\":" + String(cfg.loraOkToMqtt ? 1 : 0) + ",\"loraChanUplink\":" + String(cfg.loraChanUplink ? 1 : 0) + ",\"loraChanDownlink\":" + String(cfg.loraChanDownlink ? 1 : 0) + ",\"loraTxPower\":" + String(cfg.loraTxPower) + ",\"loraTcxo\":" + String(cfg.loraTcxo) + ",\"loraRxBoost\":" + String(cfg.loraRxBoost) + ",\"loraLdro\":" + String(cfg.loraLdro) + ",";
    j += "\"loraCsPin\":" + String(cfg.loraCsPin) + ",\"loraDio1Pin\":" + String(cfg.loraDio1Pin) + ",\"loraRstPin\":" + String(cfg.loraRstPin) + ",\"loraBusyPin\":" + String(cfg.loraBusyPin) + ",\"loraSckPin\":" + String(cfg.loraSckPin) + ",\"loraMisoPin\":" + String(cfg.loraMisoPin) + ",\"loraMosiPin\":" + String(cfg.loraMosiPin) + ",\"loraFemPwrPin\":" + String(cfg.loraFemPwrPin) + ",\"loraFemCsdPin\":" + String(cfg.loraFemCsdPin) + ",\"loraFemRxPin\":" + String(cfg.loraFemRxPin) + ",\"loraFemTxPin\":" + String(cfg.loraFemTxPin) + ",\"loraVextPin\":" + String(cfg.loraVextPin) + ",\"nodeShortName\":\"" + jsonEsc(cfg.nodeShortName) + "\",\"nodeLongName\":\"" + jsonEsc(cfg.nodeLongName) + "\",\"loraChanName\":\"" + jsonEsc(cfg.loraChanName) + "\",\"loraChanPsk\":\"" + jsonEsc(cfg.loraChanPsk) + "\",\"loraPrivKey\":\"" + jsonEsc(cfg.loraPrivKey) + "\",\"loraPubKey\":\"" + jsonEsc(cfg.loraPubKey) + "\",\"loraAllowLegacyDm\":" + String(cfg.loraAllowLegacyDm ? 1 : 0) + ",";
    j += "\"mqttEnabled\":" + String(cfg.mqttEnabled ? 1 : 0) + ",\"mqttServer\":\"" + jsonEsc(cfg.mqttServer) + "\",\"mqttPort\":" + String(cfg.mqttPort) + ",\"mqttUser\":\"" + jsonEsc(cfg.mqttUser) + "\",\"mqttPass\":\"" + jsonEsc(cfg.mqttPass) + "\",\"mqttTopic\":\"" + jsonEsc(cfg.mqttTopic) + "\",\"mqttBridgeLora\":" + String(cfg.mqttBridgeLora ? 1 : 0) + ",";
    j += "\"internalOledEnabled\":" + String(cfg.internalOledEnabled ? 1 : 0) + ",\"internalOledMirror\":" + String(cfg.internalOledMirror ? 1 : 0) + ",\"internalOledBrightness\":" + String(cfg.internalOledBrightness) + ",\"nightDimPct\":" + String(cfg.nightDimPct) + ",\"extDispBus\":" + String(cfg.extDispBus) + ",\"extDispChip\":" + String(cfg.extDispChip) + ",\"extDispColors\":" + String(cfg.extDispColors) + ",\"extDispW\":" + String(cfg.extDispW) + ",\"extDispH\":" + String(cfg.extDispH) + ",\"extDispBrightness\":" + String(cfg.extDispBrightness) + ",\"extDispSdaMosi\":" + String(cfg.extDispSdaMosi) + ",\"extDispSclSclk\":" + String(cfg.extDispSclSclk) + ",\"extDispCs\":" + String(cfg.extDispCs) + ",\"extDispDc\":" + String(cfg.extDispDc) + ",\"extDispRst\":" + String(cfg.extDispRst) + ",\"extDispBl\":" + String(cfg.extDispBl) + ",\"tftZoomPct\":" + String(cfg.tftZoomPct) + ",\"tftCropX\":" + String(cfg.tftCropX) + ",\"tftCropY\":" + String(cfg.tftCropY) + ",\"tftCropW\":" + String(cfg.tftCropW) + ",\"tftCropH\":" + String(cfg.tftCropH) + ",\"intOledSleepMode\":" + String(cfg.intOledSleepMode) + ",\"invertDisplay\":" + String(cfg.invertDisplay ? 1 : 0) + ",\"mapCropShape\":" + String(cfg.mapCropShape) + ",\"mapSnapZoom\":" + String(cfg.mapSnapZoom) + ",\"mapSnapScaleM\":" + String(cfg.mapSnapScaleM) + ",";
    j += "\"btnPin\":" + String(cfg.btnPin) + ",\"launcherBtnPin\":" + String(cfg.launcherBtnPin) + ",\"launcherScreenEnabled\":" + String(cfg.launcherScreenEnabled ? 1 : 0) + ",\"touchType\":" + String(cfg.touchType) + ",\"touchPin1\":" + String(cfg.touchPin1) + ",\"touchPin2\":" + String(cfg.touchPin2) + ",\"touchPin3\":" + String(cfg.touchPin3) + ",\"touchPin4\":" + String(cfg.touchPin4) + ",\"touchRot\":" + String(cfg.touchRot) + ",\"carouselSec\":" + String(cfg.carouselSec) + ",\"faceScreenEnabled\":" + String(cfg.faceScreenEnabled ? 1 : 0) + ",\"statusScreenEnabled\":" + String(cfg.statusScreenEnabled ? 1 : 0) + ",\"clockScreenEnabled\":" + String(cfg.clockScreenEnabled ? 1 : 0) + ",\"ntpScreenEnabled\":" + String(cfg.ntpScreenEnabled ? 1 : 0) + ",\"wifiSlideEnabled\":" + String(cfg.wifiSlideEnabled ? 1 : 0) + ",\"batSlideEnabled\":" + String(cfg.batSlideEnabled ? 1 : 0) + ",\"nodesListSlideEnabled\":" + String(cfg.nodesListSlideEnabled ? 1 : 0) + ",\"loraInfoSlideEnabled\":" + String(cfg.loraInfoSlideEnabled ? 1 : 0) + ",\"chatScreenEnabled\":" + String(cfg.chatScreenEnabled ? 1 : 0) + ",\"calScreenEnabled\":" + String(cfg.calScreenEnabled ? 1 : 0) + ",";
    String lp2 = "[", lpl = "[";
    for (int i = 0; i < 14; i++) { if (i > 0) { lp2 += ","; lpl += ","; } lp2 += String(cfg.ledPin2[i]); lpl += String(cfg.ledPol[i]); }
    lp2 += "]"; lpl += "]";
    j += "\"ledLoraPin\":" + String(cfg.ledLoraPin) + ",\"ledTimerPin\":" + String(cfg.ledTimerPin) + ",\"ledTempPin\":" + String(cfg.ledTempPin) + ",\"ledAlarmPin\":" + String(cfg.ledAlarmPin) + ",\"ledNet24Pin\":" + String(cfg.ledNet24Pin) + ",\"ledGpsPin\":" + String(cfg.ledGpsPin) + ",\"ledMqttPin\":" + String(cfg.ledMqttPin) + ",\"ledExtBatPin\":" + String(cfg.ledExtBatPin) + ",\"ledSolarPin\":" + String(cfg.ledSolarPin) + ",\"ledPin2\":" + lp2 + ",\"ledPol\":" + lpl + ",\"solarMode\":" + String(cfg.solarMode) + ",\"solarLuxMult\":" + String(cfg.solarLuxMult, 1) + ",\"rgbMode\":" + String(cfg.rgbMode) + ",\"rgbRPin\":" + String(cfg.rgbRPin) + ",\"rgbGPin\":" + String(cfg.rgbGPin) + ",\"rgbBPin\":" + String(cfg.rgbBPin) + ",";
    j += "\"usbDetectPin\":" + String(cfg.usbDetectPin) + ",\"solarAdcPin\":" + String(cfg.solarAdcPin) + ",\"solarMaxV\":" + String(cfg.solarMaxV, 1) + ",\"batAdcPin\":" + String(cfg.batAdcPin) + ",\"batDivMult\":" + String(cfg.batDivMult, 2) + ",\"batProfile\":" + String(cfg.batProfile) + ",\"pwrLogEnabled\":" + String(cfg.pwrLogEnabled ? 1 : 0) + ",\"pwrLogDays\":" + String(cfg.pwrLogDays) + ",\"pwrLogMin\":" + String(cfg.pwrLogMin) + ",\"ledNormPct\":" + String(cfg.ledNormPct) + ",\"ledErrPct\":" + String(cfg.ledErrPct) + ",\"manualClockMode\":" + String(cfg.manualClockMode ? 1 : 0) + ",\"manualClockRetMin\":" + String(cfg.manualClockRetMin) + ",\"weatherZone\":" + String(cfg.weatherZone) + ",\"i2sBclkPin\":" + String(cfg.i2sBclkPin) + ",\"i2sLrcPin\":" + String(cfg.i2sLrcPin) + ",\"i2sDinPin\":" + String(cfg.i2sDinPin) + ",\"audioVolPct\":" + String(cfg.audioVolPct) + ",\"sdCsPin\":" + String(cfg.sdCsPin) + ",\"apSsid\":\"" + jsonEsc(cfg.apSsid) + "\",\"guestPortalEnabled\":" + String(cfg.guestPortalEnabled ? 1 : 0) + ",\"adminKey\":\"" + jsonEsc(cfg.adminKey) + "\",\"adminRssiMin\":" + String(cfg.adminRssiMin) + ",\"pca9685Enabled\":" + String(cfg.pca9685Enabled ? 1 : 0) + ",\"mcp23017Enabled\":" + String(cfg.mcp23017Enabled ? 1 : 0) + ",\"proxyType\":" + String(cfg.proxyType) + ",\"proxyHost\":\"" + jsonEsc(cfg.proxyHost) + "\",\"proxyPort\":" + String(cfg.proxyPort) + ",\"proxyUser\":\"" + jsonEsc(cfg.proxyUser) + "\",\"proxyPass\":\"" + jsonEsc(cfg.proxyPass) + "\",";
    j += "\"netWeatherSlideEnabled\":" + String(cfg.netWeatherSlideEnabled ? 1 : 0) + ",\"radarMapBg\":" + String(cfg.radarMapBg ? 1 : 0) + ",";
    j += "\"mqttMaxDistKm\":" + String(cfg.mqttMaxDistKm) + ",\"dtnKeepDays\":" + String(cfg.dtnKeepDays) + ",\"dtnAutoSyncMeet\":" + String(cfg.dtnAutoSyncMeet ? 1 : 0) + ",";
    j += "\"mqtt2Enabled\":" + String(cfg.mqtt2Enabled ? 1 : 0) + ",\"mqtt2BridgeLora\":" + String(cfg.mqtt2BridgeLora ? 1 : 0) + ",\"mqtt2Server\":\"" + jsonEsc(cfg.mqtt2Server) + "\",\"mqtt2Port\":" + String(cfg.mqtt2Port) + ",\"mqtt2User\":\"" + jsonEsc(cfg.mqtt2User) + "\",\"mqtt2Pass\":\"" + jsonEsc(cfg.mqtt2Pass) + "\",\"mqtt2Topic\":\"" + jsonEsc(cfg.mqtt2Topic) + "\",";
    j += "\"mqtt3Mode\":" + String(cfg.mqtt3Mode) + ",\"mqtt3BridgeLora\":" + String(cfg.mqtt3BridgeLora ? 1 : 0) + ",\"mqtt3FailoverPrimary\":" + String(cfg.mqtt3FailoverPrimary ? 1 : 0) + ",\"mqtt3Server\":\"" + jsonEsc(cfg.mqtt3Server) + "\",\"mqtt3Port\":" + String(cfg.mqtt3Port) + ",\"mqtt3User\":\"" + jsonEsc(cfg.mqtt3User) + "\",\"mqtt3Pass\":\"" + jsonEsc(cfg.mqtt3Pass) + "\",\"mqtt3Topic\":\"" + jsonEsc(cfg.mqtt3Topic) + "\",";
    j += "\"wiredNetMode\":" + String(cfg.wiredNetMode) + ",\"ethCsPin\":" + String(cfg.ethCsPin) + ",\"ethIntPin\":" + String(cfg.ethIntPin) + ",\"ethRstPin\":" + String(cfg.ethRstPin) + ",\"usbNetMode\":" + String(cfg.usbNetMode) + ",";
    j += "\"lora1ChipType\":" + String(cfg.lora1ChipType) + ",\"lora2Role\":" + String(cfg.lora2Role) + ",\"lora2Rebroadcast\":" + String(cfg.lora2Rebroadcast) + ",\"lora2BeaconSec\":" + String(cfg.lora2BeaconSec) + ",\"lora2PosSec\":" + String(cfg.lora2PosSec) + ",\"lora2TelMin\":" + String(cfg.lora2TelMin) + ",\"lora2Enabled\":" + String(cfg.lora2Enabled ? 1 : 0) + ",\"lora2TxEnabled\":" + String(cfg.lora2TxEnabled ? 1 : 0) + ",\"lora2UseLdo\":" + String(cfg.lora2UseLdo ? 1 : 0) + ",\"loraDualBridge\":" + String(cfg.loraDualBridge ? 1 : 0) + ",\"lora2ChipType\":" + String(cfg.lora2ChipType) + ",\"lora2ChanName\":\"" + jsonEsc(cfg.lora2ChanName) + "\",\"lora2ChanPsk\":\"" + jsonEsc(cfg.lora2ChanPsk) + "\",\"lora2ChanUplink\":" + String(cfg.lora2ChanUplink ? 1 : 0) + ",\"lora2ChanDownlink\":" + String(cfg.lora2ChanDownlink ? 1 : 0) + ",\"lora2OkToMqtt\":" + String(cfg.lora2OkToMqtt ? 1 : 0) + ",\"lora2Freq\":" + String(cfg.lora2Freq, 3) + ",\"lora2FreqOffset\":" + String(cfg.lora2FreqOffset, 1) + ",\"lora2ChanNum\":" + String(cfg.lora2ChanNum) + ",\"lora2CustomModem\":" + String(cfg.lora2CustomModem ? 1 : 0) + ",\"lora2ModemPreset\":" + String(cfg.lora2ModemPreset) + ",\"lora2Bw\":" + String((int)cfg.lora2Bw) + ",\"lora2Sf\":" + String(cfg.lora2Sf) + ",\"lora2Cr\":" + String(cfg.lora2Cr) + ",\"lora2TxPower\":" + String(cfg.lora2TxPower) + ",\"lora2Tcxo\":" + String(cfg.lora2Tcxo) + ",\"lora2RxBoost\":" + String(cfg.lora2RxBoost) + ",\"lora2Ldro\":" + String(cfg.lora2Ldro) + ",";
    j += "\"lora2CsPin\":" + String(cfg.lora2CsPin) + ",\"lora2Dio1Pin\":" + String(cfg.lora2Dio1Pin) + ",\"lora2RstPin\":" + String(cfg.lora2RstPin) + ",\"lora2BusyPin\":" + String(cfg.lora2BusyPin) + ",\"lora2SckPin\":" + String(cfg.lora2SckPin) + ",\"lora2MisoPin\":" + String(cfg.lora2MisoPin) + ",\"lora2MosiPin\":" + String(cfg.lora2MosiPin) + ",\"lora2FemPwrPin\":" + String(cfg.lora2FemPwrPin) + ",\"lora2FemCsdPin\":" + String(cfg.lora2FemCsdPin) + ",\"lora2FemRxPin\":" + String(cfg.lora2FemRxPin) + ",\"lora2FemTxPin\":" + String(cfg.lora2FemTxPin) + ",";
    j += "\"analogClockScreenEnabled\":" + String(cfg.analogClockScreenEnabled ? 1 : 0) + ",\"analogSecHand\":" + String(cfg.analogSecHand ? 1 : 0) + ",\"analogSkin\":" + String(cfg.analogSkin) + ",\"analogShape\":" + String(cfg.analogShape) + ",\"analogBoxPos\":" + String(cfg.analogBoxPos) + ",\"analogTopFmt\":" + String(cfg.analogTopFmt) + ",\"analogBotFmt\":" + String(cfg.analogBotFmt) + ",\"analogLeftFmt\":" + String(cfg.analogLeftFmt) + ",\"analogRightFmt\":" + String(cfg.analogRightFmt) + ",\"matrixStatusScreenEnabled\":" + String(cfg.matrixStatusScreenEnabled ? 1 : 0) + ",\"mapScreenEnabled\":" + String(cfg.mapScreenEnabled ? 1 : 0) + ",\"radarScreenEnabled\":" + String(cfg.radarScreenEnabled ? 1 : 0) + ",\"radarScaleM\":" + String(cfg.radarScaleM) + ",\"radarFilter\":" + String(cfg.radarFilter) + ",";
    String rxJ = "[", mcJ = "[", bsJ = "[", uhJ = "[";
    for (int i = 0; i < 4; i++) {
      if (i > 0) rxJ += ",";
      const auto &r = cfg.radioEx[i];
      rxJ += "{\"ct\":" + String(r.chipType) + ",\"tx\":" + String(r.txEnabled?1:0) + ",\"ld\":" + String(r.useLdo?1:0) + ",\"br\":" + String(r.bridgeAll?1:0) + ",\"fq\":" + String(r.freq,3) + ",\"fo\":" + String(r.freqOffset,1) + ",\"cn\":" + String(r.chanNum) + ",\"mp\":" + String(r.modemPreset) + ",\"cm\":" + String(r.customModem?1:0) + ",\"bw\":" + String((int)r.bw) + ",\"sf\":" + String(r.sf) + ",\"cr\":" + String(r.cr) + ",\"pw\":" + String(r.txPower) + ",\"tc\":" + String(r.tcxo) + ",\"rb\":" + String(r.rxBoost) + ",\"rl\":" + String(r.role) + ",\"re\":" + String(r.rebroadcast) + ",\"bc\":" + String(r.beaconSec) + ",\"ps\":" + String(r.posSec) + ",\"tm\":" + String(r.telMin) + ",\"nm\":\"" + jsonEsc(r.chanName) + "\",\"pk\":\"" + jsonEsc(r.chanPsk) + "\",\"up\":" + String(r.chanUplink?1:0) + ",\"dn\":" + String(r.chanDownlink?1:0) + ",\"ok\":" + String(r.okToMqtt?1:0) + ",\"p1\":" + String(r.csPin) + ",\"p2\":" + String(r.dio1Pin) + ",\"p3\":" + String(r.rstPin) + ",\"p4\":" + String(r.busyPin) + ",\"p5\":" + String(r.sckPin) + ",\"p6\":" + String(r.misoPin) + ",\"p7\":" + String(r.mosiPin) + ",\"f1\":" + String(r.femPwrPin) + ",\"f2\":" + String(r.femCsdPin) + ",\"f3\":" + String(r.femRxPin) + ",\"f4\":" + String(r.femTxPin) + "}";
    }
    for (int i = 0; i < 6; i++) {
      if (i > 0) mcJ += ",";
      mcJ += "{\"en\":" + String(cfg.mqttCh[i].enabled ? 1 : 0) + ",\"br\":" + String(cfg.mqttCh[i].bridgeLora ? 1 : 0) + ",\"px\":" + String(cfg.mqttCh[i].useProxy ? 1 : 0) + ",\"enc\":" + String(cfg.mqttCh[i].encEnabled ? 1 : 0) + ",\"jsn\":" + String(cfg.mqttCh[i].jsonEnabled ? 1 : 0) + ",\"tls\":" + String(cfg.mqttCh[i].tlsEnabled ? 1 : 0) + ",\"pxc\":" + String(cfg.mqttCh[i].proxyClient ? 1 : 0) + ",\"sv\":\"" + jsonEsc(cfg.mqttCh[i].server) + "\",\"pt\":" + String(cfg.mqttCh[i].port) + ",\"us\":\"" + jsonEsc(cfg.mqttCh[i].user) + "\",\"pw\":\"" + jsonEsc(cfg.mqttCh[i].pass) + "\",\"tp\":\"" + jsonEsc(cfg.mqttCh[i].topic) + "\"}";
    }

    for (int i = 0; i < 10; i++) {
      if (i > 0) bsJ += ",";
      bsJ += "{\"dt\":" + String(cfg.busSlot[i].devType) + ",\"bt\":" + String(cfg.busSlot[i].busType) + ",\"p1\":" + String(cfg.busSlot[i].pin1) + ",\"p2\":" + String(cfg.busSlot[i].pin2) + ",\"p3\":" + String(cfg.busSlot[i].pin3) + ",\"p4\":" + String(cfg.busSlot[i].pin4) + ",\"bd\":" + String(cfg.busSlot[i].baudOrAddr) + ",\"en\":" + String(cfg.busSlot[i].enabled?1:0) + ",\"lb\":\"" + jsonEsc(cfg.busSlot[i].label) + "\"}";
    }
    for (int i = 0; i < 8; i++) {
      if (i > 0) uhJ += ",";
      uhJ += "{\"dt\":" + String(cfg.usbHub[i].devType) + ",\"en\":" + String(cfg.usbHub[i].enabled?1:0) + ",\"lb\":\"" + jsonEsc(cfg.usbHub[i].label) + "\"}";
    }
    rxJ += "]"; mcJ += "]"; bsJ += "]"; uhJ += "]";
    j += "\"proxyRouteMask\":" + String(cfg.proxyRouteMask) + ",\"radioEx\":" + rxJ + ",\"mqttCh\":" + mcJ + ",\"busSlot\":" + bsJ + ",\"usbHub\":" + uhJ + ",";
    j += "\"compassModel\":" + String(cfg.compassModel) + ",\"magDeclination\":" + String(cfg.magDeclination, 1) + ",\"magMountOffset\":" + String(cfg.magMountOffset) + ",\"extBatEnabled\":" + String(cfg.extBatEnabled ? 1 : 0) + ",\"extBatAdcPin\":" + String(cfg.extBatAdcPin) + ",\"extBatDivMult\":" + String(cfg.extBatDivMult, 2) + ",\"uiLang\":" + String(cfg.uiLang) + ",\"hwPresetId\":\"" + jsonEsc(cfg.hwPresetId) + "\",\"enabledModulesMask\":" + String(cfg.enabledModulesMask) + ",";
    j += "\"car\":{\"powerType\":" + String(cfg.car.powerType) + ",\"canMode\":" + String(cfg.car.canMode) + ",\"canPin1\":" + String(cfg.car.canPin1) + ",\"canPin2\":" + String(cfg.car.canPin2) + ",\"canSpeed\":" + String(cfg.car.canSpeed) + ",\"tempEngPin\":" + String(cfg.car.tempEngPin) + ",\"tempCabPin\":" + String(cfg.car.tempCabPin) + ",\"rpmPin\":" + String(cfg.car.rpmPin) + ",\"cylCount\":" + String(cfg.car.cylCount) + ",\"speedPin\":" + String(cfg.car.speedPin) + ",\"speedPpm\":" + String(cfg.car.speedPpm) + ",\"fuelPin\":" + String(cfg.car.fuelPin) + ",\"fuelMode\":" + String(cfg.car.fuelMode) + ",\"fuelTankL\":" + String(cfg.car.fuelTankL) + ",\"fuelBaseL100\":" + String(cfg.car.fuelBaseL100, 1) + ",\"fuelR0\":" + String(cfg.car.fuelR0) + ",\"fuelR50\":" + String(cfg.car.fuelR50) + ",\"fuelR100\":" + String(cfg.car.fuelR100) + ",\"fuelFlapMotPin\":" + String(cfg.car.fuelFlapMotPin) + ",\"fuelFlapSwPin\":" + String(cfg.car.fuelFlapSwPin) + ",\"pAccPin\":" + String(cfg.car.pAccPin) + ",\"pIgnPin\":" + String(cfg.car.pIgnPin) + ",\"pBatPin\":" + String(cfg.car.pBatPin) + ",\"pGenPin\":" + String(cfg.car.pGenPin) + ",\"pPcPin\":" + String(cfg.car.pPcPin) + ",\"pHub5vPin\":" + String(cfg.car.pHub5vPin) + ",\"pDivMult\":" + String(cfg.car.pDivMult, 2) + ",\"pGenThr\":" + String(cfg.car.pGenThr, 1) + ",\"starterLockPin\":" + String(cfg.car.starterLockPin) + ",\"sirenPin\":" + String(cfg.car.sirenPin) + ",\"drlPin\":" + String(cfg.car.drlPin) + ",\"rfidCsPin\":" + String(cfg.car.rfidCsPin) + ",\"rfidIrqPin\":" + String(cfg.car.rfidIrqPin) + ",\"rfidUids\":\"" + jsonEsc(cfg.car.rfidUids) + "\",\"remoteMode\":" + String(cfg.car.remoteMode) + ",\"remotePin\":" + String(cfg.car.remotePin) + ",\"remoteMac\":\"" + jsonEsc(cfg.car.remoteMac) + "\",\"remotePass\":\"" + jsonEsc(cfg.car.remotePass) + "\",\"remoteParanoid\":" + String(cfg.car.remoteParanoid ? 1 : 0) + ",\"doorSwMode\":" + String(cfg.car.doorSwMode) + ",\"doorFlPin\":" + String(cfg.car.doorFlPin) + ",\"doorFrPin\":" + String(cfg.car.doorFrPin) + ",\"doorRlPin\":" + String(cfg.car.doorRlPin) + ",\"doorRrPin\":" + String(cfg.car.doorRrPin) + ",\"hoodSwPin\":" + String(cfg.car.hoodSwPin) + ",\"trunkSwPin\":" + String(cfg.car.trunkSwPin) + ",\"trunkMotPin\":" + String(cfg.car.trunkMotPin) + ",\"hoodMotPin\":" + String(cfg.car.hoodMotPin) + ",\"czType\":" + String(cfg.car.czType) + ",\"czOpenPin\":" + String(cfg.car.czOpenPin) + ",\"czClosePin\":" + String(cfg.car.czClosePin) + ",\"czStatPin\":" + String(cfg.car.czStatPin) + ",\"cz5wPin\":" + String(cfg.car.cz5wPin) + ",\"seatDrvPin\":" + String(cfg.car.seatDrvPin) + ",\"seatPasPin\":" + String(cfg.car.seatPasPin) + ",\"beltDrvPin\":" + String(cfg.car.beltDrvPin) + ",\"beltPasPin\":" + String(cfg.car.beltPasPin) + ",\"liqOilPin\":" + String(cfg.car.liqOilPin) + ",\"liqCoolPin\":" + String(cfg.car.liqCoolPin) + ",\"liqWashPin\":" + String(cfg.car.liqWashPin) + ",\"revSwPin\":" + String(cfg.car.revSwPin) + ",\"sonarTrigPin\":" + String(cfg.car.sonarTrigPin) + ",\"sonarEchoPin\":" + String(cfg.car.sonarEchoPin) + ",\"buzCabPin\":" + String(cfg.car.buzCabPin) + ",\"buzRevPin\":" + String(cfg.car.buzRevPin) + ",\"cam1Mode\":" + String(cfg.car.cam1Mode) + ",\"cam1Pin\":" + String(cfg.car.cam1Pin) + ",\"cam2Mode\":" + String(cfg.car.cam2Mode) + ",\"cam2Pin\":" + String(cfg.car.cam2Pin) + ",\"cam2Fps\":" + String(cfg.car.cam2Fps) + ",\"evGas1Pin\":" + String(cfg.car.evGas1Pin) + ",\"evGas2Pin\":" + String(cfg.car.evGas2Pin) + ",\"evPwmPin\":" + String(cfg.car.evPwmPin) + ",\"evBrakePin\":" + String(cfg.car.evBrakePin) + ",\"evPrndPin\":" + String(cfg.car.evPrndPin) + ",\"evContPrePin\":" + String(cfg.car.evContPrePin) + ",\"evContMainPin\":" + String(cfg.car.evContMainPin) + ",\"evDcdcPin\":" + String(cfg.car.evDcdcPin) + ",\"evPumpPin\":" + String(cfg.car.evPumpPin) + ",\"evChgLockPin\":" + String(cfg.car.evChgLockPin) + ",\"dashRole\":" + String(cfg.car.dashRole) + ",\"dashSkin\":" + String(cfg.car.dashSkin) + ",\"dashLayout\":" + String(cfg.car.dashLayout) + ",\"srcSpeed\":" + String(cfg.car.srcSpeed) + ",\"srcRpm\":" + String(cfg.car.srcRpm) + ",\"srcFuel\":" + String(cfg.car.srcFuel) + ",\"gearMode\":" + String(cfg.car.gearMode) + ",\"gearRPin\":" + String(cfg.car.gearRPin) + ",\"gearNPin\":" + String(cfg.car.gearNPin) + ",\"gear1Pin\":" + String(cfg.car.gear1Pin) + ",\"gear2Pin\":" + String(cfg.car.gear2Pin) + ",\"gear3Pin\":" + String(cfg.car.gear3Pin) + ",\"gear4Pin\":" + String(cfg.car.gear4Pin) + ",\"gear5Pin\":" + String(cfg.car.gear5Pin) + ",\"gear6Pin\":" + String(cfg.car.gear6Pin) + ",\"dashMosi\":" + String(cfg.car.dashMosi) + ",\"dashSclk\":" + String(cfg.car.dashSclk) + ",\"dashDc\":" + String(cfg.car.dashDc) + ",\"dashBl\":" + String(cfg.car.dashBl) + ",\"scrChip\":[" + String(cfg.car.scrChip[0]) + "," + String(cfg.car.scrChip[1]) + "," + String(cfg.car.scrChip[2]) + "," + String(cfg.car.scrChip[3]) + "," + String(cfg.car.scrChip[4]) + "],\"scrCs\":[" + String(cfg.car.scrCs[0]) + "," + String(cfg.car.scrCs[1]) + "," + String(cfg.car.scrCs[2]) + "," + String(cfg.car.scrCs[3]) + "," + String(cfg.car.scrCs[4]) + "],\"scrRole\":[" + String(cfg.car.scrRole[0]) + "," + String(cfg.car.scrRole[1]) + "," + String(cfg.car.scrRole[2]) + "," + String(cfg.car.scrRole[3]) + "," + String(cfg.car.scrRole[4]) + "]}}";
    return j;
}

void applyJsonConfigString(const String &rawBody);

void registerConfigRoutes() {
  server.on("/api/config", HTTP_GET, []() {
    server.send(200, "application/json", buildFullConfigJson());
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
    String extHtml = "";
    for (int i = 0; i < 4; i++) {
      if (cfg.extSens[i].model == 0) continue;
      String al = String(cfg.extSens[i].alias); al.trim(); if (al.length() == 0) al = "I2C#" + String(i + 1);
      if (extHtml.length() > 0) extHtml += "<br>";
      extHtml += "<b>" + jsonEsc(al) + ":</b> " + fmtTemp(state.extTemp[i]) + " / " + (isnan(state.extHum[i]) ? "--" : String(state.extHum[i], 0) + "%");
    }
    if (extHtml.length() == 0) extHtml = "Внешн.: не подключены";
    String netStr = fmtTemp(state.netTemp) + " / " + (isnan(state.netHum) ? "--" : String(state.netHum, 0) + "%");
    String wSpdStr = isnan(state.netWindSpeed) ? "null" : String(state.netWindSpeed, 1);
    bool aiAlive = state.pcOnline || (state.lastAiPollMs > 0 && millis() - state.lastAiPollMs < 45000UL);
    String hdgStr = state.headingValid ? String(state.curHeadingDeg, 1) : "-1";
    bool isApOnly = ((WiFi.getMode() & WIFI_AP) != 0 && WiFi.status() != WL_CONNECTED);
    String numTel = "";
    if (!isnan(state.homeTemp)) numTel += "\"ht\":" + String(state.homeTemp, 1) + ",";
    if (!isnan(state.homeHum)) numTel += "\"hh\":" + String(state.homeHum, 0) + ",";
    if (!isnan(state.homePress)) numTel += "\"hp\":" + String(state.homePress, 0) + ",";
    if (!isnan(state.homeLight)) numTel += "\"hl\":" + String(state.homeLight, 0) + ",";
    if (!isnan(state.homeWind)) numTel += "\"hw\":" + String(state.homeWind, 1) + ",";
    if (state.batPct >= 0) numTel += "\"bat\":" + String(state.batPct) + ",";
    String j = "{\"sn\":\"" + jsonEsc(cfg.nodeShortName) + "\",\"ln\":\"" + jsonEsc(cfg.nodeLongName) + "\"," + numTel;
    j += "\"gpsTime\":\"" + formatTimeHMS(gpsLoc) + "\",\"netTime\":\"" + formatTimeHMS(netLoc) + "\",\"loraTime\":\"" + formatTimeHMS(loraLoc) + "\",\"espTime\":\"" + formatTimeHMS(espLoc) + "\",";
    j += "\"lat\":" + String(state.curLat, 8) + ",\"lon\":" + String(state.curLon, 8) + ",\"hdg\":" + hdgStr + ",\"mapSc\":" + String(cfg.mapSnapScaleM) + ",\"mapZm\":" + String(cfg.mapSnapZoom) + ",";
    j += "\"tAuto\":" + String(state.timeSrcAuto) + ",\"tMan\":" + String(state.timeSrcManual) + ",\"aiOn\":" + String(aiAlive ? 1 : 0) + ",\"mCar\":" + String(cfg.manualCarousel ? 1 : 0) + ",\"mClk\":" + String(cfg.manualClockMode ? 1 : 0) + ",\"almEn\":" + String(cfg.alarmEnabled ? 1 : 0) + ",";
    j += "\"sats\":" + String(state.gpsSats) + ",\"acc\":\"" + fmtDist(state.accuracyMeters) + "\",\"pwrStr\":\"" + jsonEsc(pwrStr) + "\",\"taStr\":\"" + jsonEsc(taStr) + "\",";
    j += "\"homeStr\":\"" + jsonEsc(homeStr) + "\",\"extSensHtml\":\"" + extHtml + "\",\"netStr\":\"" + jsonEsc(netStr) + "\",\"wCode\":" + String(state.netWeatherCode) + ",\"wSpd\":" + wSpdStr + ",\"wDir\":" + String(state.netWindDir) + ",";
    j += "\"ip\":\"" + state.ipAddress + "\",\"apMode\":" + String(isApOnly ? 1 : 0) + ",\"mq1en\":" + String(cfg.mqttEnabled ? 1 : 0) + ",\"mq2en\":" + String(cfg.mqtt2Enabled ? 1 : 0) + ",\"mq3en\":" + String(cfg.mqtt3Mode > 0 ? 1 : 0) + ",\"mqtt\":" + String(state.mqttConnected ? 1 : 0) + ",\"mq2\":" + String(state.mqtt2Connected ? 1 : 0) + ",\"mq3\":" + String(state.mqtt3Connected ? 1 : 0) + ",";
    j += "\"b1\":" + String((int)cfg.loraFreq) + ",\"b2\":" + String((int)cfg.lora2Freq) + ",\"l2en\":" + String(cfg.lora2Enabled ? 1 : 0) + ",\"l2dbg\":\"" + jsonEsc(state.lora2Debug) + "\",\"l2rx\":" + String(state.lora2RxCount) + ",\"l2tx\":" + String(state.lora2TxCount) + ",";
    j += "\"ldbg\":\"" + jsonEsc(state.loraDebug) + "\",\"lrx\":" + String(state.loraRxCount) + ",\"ltx\":" + String(state.loraTxCount) + ",\"r1\":" + String(state.relay1State ? 1 : 0) + ",\"r2\":" + String(state.relay2State ? 1 : 0) + ",\"chat\":[";
    size_t cStart = (state.chatHistory.size() > 30) ? (state.chatHistory.size() - 30) : 0;
    for (size_t i = cStart; i < state.chatHistory.size(); i++) {
      if (i > cStart) j += ",";
      const auto &m = state.chatHistory.at(i);
      j += "{\"id\":" + String(m.msgId) + ",\"p\":\"" + jsonEsc(m.peerId) + "\",\"t\":\"" + m.timeStr + "\",\"dt\":\"" + jsonEsc(m.fullDateStr) + "\",\"s\":\"" + jsonEsc(m.sender) + "\",\"txt\":\"" + jsonEsc(m.text) + "\",\"rx\":\"" + jsonEsc(m.reactions) + "\",\"v\":" + String(m.viaMask) + "}";
    }
    j += "]}";
    server.send(200, "application/json; charset=utf-8", j);
  });
  server.on("/api/nodes_state", HTTP_GET, []() {
    String j = "{\"nodes\":[";
    time_t actLoc = getActiveLocalTime();
    time_t nowUtc = (actLoc > 0) ? (actLoc - cfg.gmtOffsetSec) : time(nullptr);
    std::vector<size_t> ord;
    ord.reserve(state.loraNodes.size());
    for (size_t i = 0; i < state.loraNodes.size(); i++) ord.push_back(i);

    for (size_t k = 0; k < ord.size(); k++) {
      if (k > 0) j += ",";
      const auto &n = state.loraNodes.at(ord[k]);
      String th = "";
      if (!isnan(n.temp)) th += "T:" + fmtTemp(n.temp) + " ";
      if (!isnan(n.hum)) th += "H:" + String(n.hum, 0) + "% ";
      if (!isnan(n.press)) th += "P:" + String((int)n.press) + " ";
      if (n.co2 > 0) th += "CO2:" + String(n.co2) + " ";
      if (n.pm25 >= 0) th += "PM2.5:" + String(n.pm25) + " ";
      if (n.batPct > 100) th += "B:Сеть";
      else if (n.batPct >= 0) th += "B:" + String(n.batPct) + "%";
      th.trim(); if (th.length() == 0) th = "--";
      unsigned long agoSec = (n.via == "IP" && n.lastSeen > 0 && millis() >= n.lastSeen)
                             ? ((millis() - n.lastSeen) / 1000UL)
                             : ((n.lastSeenEpoch > 1700000000UL && nowUtc >= (time_t)n.lastSeenEpoch)
                                ? (unsigned long)((uint32_t)nowUtc - n.lastSeenEpoch)
                                : ((millis() >= n.lastSeen) ? ((millis() - n.lastSeen) / 1000UL) : 0));
      char pkB64[64] = {0}; size_t pkOutL = 0;
      if (n.hasPubKey) mbedtls_base64_encode((uint8_t*)pkB64, sizeof(pkB64), &pkOutL, n.pubKey, SZ_32);
      j += "{\"id\":\"" + jsonEsc(n.id) + "\",\"imp\":" + String(n.isImported ? 1 : 0) + ",\"live\":" + String(n.lastSeen > 0 ? 1 : 0) + ",\"ts\":" + String(n.lastSeenEpoch) + ",\"name\":\"" + jsonEsc(n.shortName) + "\",\"lname\":\"" + jsonEsc(n.longName.length() > 0 ? n.longName : n.shortName) + "\",\"alias\":\"" + jsonEsc(n.aliasName) + "\",\"note\":\"" + jsonEsc(n.note) + "\",\"via\":\"" + n.via + "\",\"th\":\"" + jsonEsc(th) + "\",\"rssi\":" + String(n.rssi) + ",\"snr\":" + String(n.snr, 1) + ",\"bat\":" + String(n.batPct) + ",\"bv\":" + String(n.batVolts, 2) + ",\"lat\":" + String(n.lat, 5) + ",\"lon\":" + String(n.lon, 5) + ",\"alt\":" + String((int)n.alt) + ",\"pki\":" + String(n.hasPubKey ? 1 : 0) + ",\"pk\":\"" + String(pkB64) + "\",\"rl\":" + String(n.role) + ",\"hw\":" + String(n.hwModel) + ",\"hops\":" + String(n.hopsAway) + ",\"hid\":" + String(n.isHidden ? 1 : 0) + ",\"fav\":" + String(n.isFavorite ? 1 : 0) + ",\"mut\":" + String(n.isMuted ? 1 : 0) + ",\"ign\":" + String(n.isIgnored ? 1 : 0) + ",\"ago\":" + String(agoSec) + ",\"sel\":" + String(n.selectedForScreen ? 1 : 0) + ",\"zn\":" + String(n.zoneTag) + ",\"br\":" + String(n.bridgeMode) + "}";
    }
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
    String rawBody = server.arg("plain");
    cfg.cleanBootMode = false;
    applyJsonConfigString(rawBody);
    server.send(200, "text/plain", "OK");
  });
}

void applyJsonConfigString(const String &rawBody) {
    auto findJsonVal = [&](const String &k, bool &found) -> String {

      found = false;
      String pat = "\"" + k + "\":";
      int i = rawBody.indexOf(pat);
      if (i < 0) { if (server.hasArg(k)) { found = true; return server.arg(k); } return ""; }
      found = true; i += pat.length();
      while (i < (int)rawBody.length() && rawBody[i] == ' ') i++;
      if (i < (int)rawBody.length() && rawBody[i] == '"') {
        i++;
        String res = "";
        while (i < (int)rawBody.length()) {
          char c = rawBody[i++];
          if (c == '\\' && i < (int)rawBody.length()) { char n = rawBody[i++]; if (n == 'n') res += '\n'; else if (n != 'r') res += n; }
          else if (c == '"') break;
          else res += c;
        }
        return res;
      }
      int e = i;
      while (e < (int)rawBody.length() && rawBody[e] != ',' && rawBody[e] != '}' && rawBody[e] != ' ') e++;
      return rawBody.substring(i, e);
    };

    struct BodyHelper {
      decltype(findJsonVal) &fn;
      bool hasArg(const String &k) { bool f = false; fn(k, f); return f; }
      String arg(const String &k) { bool f = false; return fn(k, f); }
    } bodySrv{findJsonVal};
    #define server bodySrv
    if (server.hasArg("radio24Mode")) cfg.radio24Mode = server.arg("radio24Mode").toInt();
    if (server.hasArg("wifiTxPower")) cfg.wifiTxPower = server.arg("wifiTxPower").toInt();
    if (server.hasArg("wifiLongRange")) cfg.wifiLongRange = (server.arg("wifiLongRange") == "1");
    if (server.hasArg("manualCarousel")) cfg.manualCarousel = (server.arg("manualCarousel") == "1");
    if (server.hasArg("manualClockMode")) cfg.manualClockMode = (server.arg("manualClockMode") == "1");
    if (server.hasArg("manualClockRetMin")) cfg.manualClockRetMin = constrain(server.arg("manualClockRetMin").toInt(), 1, 9);
    if (server.hasArg("extDispColors")) cfg.extDispColors = server.arg("extDispColors").toInt();
    if (server.hasArg("mapCropShape")) cfg.mapCropShape = server.arg("mapCropShape").toInt();
    if (server.hasArg("mapSnapZoom")) cfg.mapSnapZoom = server.arg("mapSnapZoom").toInt();
    if (server.hasArg("mapSnapScaleM")) cfg.mapSnapScaleM = server.arg("mapSnapScaleM").toInt();
    if (server.hasArg("wifiSlideEnabled")) cfg.wifiSlideEnabled = (server.arg("wifiSlideEnabled") == "1");
    if (server.hasArg("batSlideEnabled")) cfg.batSlideEnabled = (server.arg("batSlideEnabled") == "1");
    if (server.hasArg("nodesListSlideEnabled")) cfg.nodesListSlideEnabled = (server.arg("nodesListSlideEnabled") == "1");
    if (server.hasArg("loraInfoSlideEnabled")) cfg.loraInfoSlideEnabled = (server.arg("loraInfoSlideEnabled") == "1");
    if (server.hasArg("proxyType")) cfg.proxyType = server.arg("proxyType").toInt();
    if (server.hasArg("proxyHost")) strlcpy(cfg.proxyHost, server.arg("proxyHost").c_str(), sizeof(cfg.proxyHost));
    if (server.hasArg("proxyPort")) cfg.proxyPort = server.arg("proxyPort").toInt();
    if (server.hasArg("proxyUser")) strlcpy(cfg.proxyUser, server.arg("proxyUser").c_str(), sizeof(cfg.proxyUser));
    if (server.hasArg("proxyPass")) strlcpy(cfg.proxyPass, server.arg("proxyPass").c_str(), sizeof(cfg.proxyPass));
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
    if (server.hasArg("fixedLat")) { String la = server.arg("fixedLat"); la.replace(",", "."); cfg.fixedLat = la.toDouble(); if (cfg.coordSource == 2 || !state.gpsHasFix) state.curLat = cfg.fixedLat; }
    if (server.hasArg("fixedLon")) { String lo = server.arg("fixedLon"); lo.replace(",", "."); cfg.fixedLon = lo.toDouble(); if (cfg.coordSource == 2 || !state.gpsHasFix) state.curLon = cfg.fixedLon; }
    if (server.hasArg("fixedAlt")) { String al = server.arg("fixedAlt"); al.replace(",", "."); cfg.fixedAlt = al.toFloat(); state.curAlt = cfg.fixedAlt; }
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
    if (server.hasArg("extI2cSda")) cfg.extI2cSda = server.arg("extI2cSda").toInt();
    if (server.hasArg("extI2cScl")) cfg.extI2cScl = server.arg("extI2cScl").toInt();
    for (int i = 0; i < 4; i++) {
      String is = String(i);
      if (server.hasArg("esm_" + is)) cfg.extSens[i].model = server.arg("esm_" + is).toInt();
      if (server.hasArg("esa_" + is)) strlcpy(cfg.extSens[i].alias, server.arg("esa_" + is).c_str(), SZ_16);
      if (server.hasArg("esz_" + is)) cfg.extSens[i].zone = server.arg("esz_" + is).toInt();
      if (server.hasArg("ess_" + is)) cfg.extSens[i].onScreen = (server.arg("ess_" + is) == "1");
      if (server.hasArg("esl_" + is)) cfg.extSens[i].toLora = (server.arg("esl_" + is) == "1");
    }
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
    if (server.hasArg("loraTelMin")) cfg.loraTelMin = server.arg("loraTelMin").toInt();
    if (server.hasArg("ipAutoPollEnabled")) cfg.ipAutoPollEnabled = (server.arg("ipAutoPollEnabled") == "1");
    if (server.hasArg("ipAutoPollMin")) cfg.ipAutoPollMin = constrain(server.arg("ipAutoPollMin").toInt(), 1, 99);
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
    if (server.hasArg("tftZoomPct")) cfg.tftZoomPct = server.arg("tftZoomPct").toInt();
    if (server.hasArg("tftCropX")) cfg.tftCropX = server.arg("tftCropX").toInt();
    if (server.hasArg("tftCropY")) cfg.tftCropY = server.arg("tftCropY").toInt();
    if (server.hasArg("tftCropW")) cfg.tftCropW = server.arg("tftCropW").toInt();
    if (server.hasArg("tftCropH")) cfg.tftCropH = server.arg("tftCropH").toInt();
    if (server.hasArg("invertDisplay")) cfg.invertDisplay = (server.arg("invertDisplay") == "1");
    auto rawVal = [&](const char* k) -> String {
      String pat = "\"" + String(k) + "\":\"";
      int i = rawBody.indexOf(pat);
      if (i < 0) return "";
      i += pat.length();
      int e = rawBody.indexOf("\"", i);
      return (e > i) ? rawBody.substring(i, e) : "";
    };
    String vTmp;
    if ((vTmp = rawVal("extDispW")).length() > 0) cfg.extDispW = vTmp.toInt();
    if ((vTmp = rawVal("extDispH")).length() > 0) cfg.extDispH = vTmp.toInt();
    if ((vTmp = rawVal("tftZoomPct")).length() > 0) cfg.tftZoomPct = vTmp.toInt();
    if ((vTmp = rawVal("tftCropX")).length() > 0) cfg.tftCropX = vTmp.toInt();
    if ((vTmp = rawVal("tftCropY")).length() > 0) cfg.tftCropY = vTmp.toInt();
    if ((vTmp = rawVal("tftCropW")).length() > 0) cfg.tftCropW = vTmp.toInt();
    if ((vTmp = rawVal("tftCropH")).length() > 0) cfg.tftCropH = vTmp.toInt();
    if ((vTmp = rawVal("extDispSdaMosi")).length() > 0) cfg.extDispSdaMosi = vTmp.toInt();
    if ((vTmp = rawVal("extDispSclSclk")).length() > 0) cfg.extDispSclSclk = vTmp.toInt();
    if ((vTmp = rawVal("extDispCs")).length() > 0) cfg.extDispCs = vTmp.toInt();
    if ((vTmp = rawVal("extDispDc")).length() > 0) cfg.extDispDc = vTmp.toInt();
    if ((vTmp = rawVal("extDispRst")).length() > 0) cfg.extDispRst = vTmp.toInt();
    if ((vTmp = rawVal("extDispBl")).length() > 0) cfg.extDispBl = vTmp.toInt();
    if ((vTmp = rawVal("wifiSlideEnabled")).length() > 0) cfg.wifiSlideEnabled = (vTmp == "1");
    if ((vTmp = rawVal("batSlideEnabled")).length() > 0) cfg.batSlideEnabled = (vTmp == "1");
    if ((vTmp = rawVal("nodesListSlideEnabled")).length() > 0) cfg.nodesListSlideEnabled = (vTmp == "1");
    if ((vTmp = rawVal("loraInfoSlideEnabled")).length() > 0) cfg.loraInfoSlideEnabled = (vTmp == "1");
    if ((vTmp = rawVal("proxyType")).length() > 0) cfg.proxyType = vTmp.toInt();
    if ((vTmp = rawVal("proxyHost")).length() > 0) strlcpy(cfg.proxyHost, vTmp.c_str(), sizeof(cfg.proxyHost));
    if ((vTmp = rawVal("proxyPort")).length() > 0) cfg.proxyPort = vTmp.toInt();
    if ((vTmp = rawVal("proxyUser")).length() > 0) strlcpy(cfg.proxyUser, vTmp.c_str(), sizeof(cfg.proxyUser));
    if ((vTmp = rawVal("proxyPass")).length() > 0) strlcpy(cfg.proxyPass, vTmp.c_str(), sizeof(cfg.proxyPass));
    if ((vTmp = rawVal("proxyRouteMask")).length() > 0) cfg.proxyRouteMask = vTmp.toInt();
    if (server.hasArg("btnPin")) cfg.btnPin = server.arg("btnPin").toInt();
    if (server.hasArg("btn5Mode")) cfg.btn5Mode = (server.arg("btn5Mode") == "1");
    if (server.hasArg("prgExtPin")) cfg.prgExtPin = server.arg("prgExtPin").toInt();
    if (server.hasArg("menuBtnPin")) cfg.menuBtnPin = server.arg("menuBtnPin").toInt();
    if (server.hasArg("upBtnPin")) cfg.upBtnPin = server.arg("upBtnPin").toInt();
    if (server.hasArg("downBtnPin")) cfg.downBtnPin = server.arg("downBtnPin").toInt();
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
    if (server.hasArg("pwrLogEnabled")) cfg.pwrLogEnabled = (server.arg("pwrLogEnabled") == "1");
    if (server.hasArg("pwrLogDays")) cfg.pwrLogDays = constrain(server.arg("pwrLogDays").toInt(), 1, 200);
    if (server.hasArg("pwrLogMin")) cfg.pwrLogMin = server.arg("pwrLogMin").toInt();
    if (server.hasArg("pca9685Enabled")) cfg.pca9685Enabled = (server.arg("pca9685Enabled") == "1");
    if (server.hasArg("mcp23017Enabled")) cfg.mcp23017Enabled = (server.arg("mcp23017Enabled") == "1");
    if (server.hasArg("ledWifiPin")) cfg.ledWifiPin = server.arg("ledWifiPin").toInt();
    if (server.hasArg("ledBlePin")) cfg.ledBlePin = server.arg("ledBlePin").toInt();
    if (server.hasArg("ledUsbPin")) cfg.ledUsbPin = server.arg("ledUsbPin").toInt();
    if (server.hasArg("ledChgPin")) cfg.ledChgPin = server.arg("ledChgPin").toInt();
    if (server.hasArg("ledBatPin")) cfg.ledBatPin = server.arg("ledBatPin").toInt();
    if (server.hasArg("ledAiPin")) cfg.ledAiPin = server.arg("ledAiPin").toInt();
    if (server.hasArg("ledNetPin")) cfg.ledNetPin = server.arg("ledNetPin").toInt();
    if (server.hasArg("ledExtBatPin")) cfg.ledExtBatPin = server.arg("ledExtBatPin").toInt();
    if (server.hasArg("ledSolarPin")) cfg.ledSolarPin = server.arg("ledSolarPin").toInt();
    for (int i = 0; i < 14; i++) {
      if (server.hasArg("ld2_" + String(i))) cfg.ledPin2[i] = server.arg("ld2_" + String(i)).toInt();
      if (server.hasArg("ldp_" + String(i))) cfg.ledPol[i] = server.arg("ldp_" + String(i)).toInt();
    }
    if (server.hasArg("solarMode")) cfg.solarMode = server.arg("solarMode").toInt();
    if (server.hasArg("solarLuxMult")) { String sl = server.arg("solarLuxMult"); sl.replace(",", "."); cfg.solarLuxMult = sl.toFloat(); }
    if (server.hasArg("intOledSleepMode")) cfg.intOledSleepMode = server.arg("intOledSleepMode").toInt();
    if (server.hasArg("weatherZone")) cfg.weatherZone = server.arg("weatherZone").toInt();
    if (server.hasArg("i2sBclkPin")) cfg.i2sBclkPin = server.arg("i2sBclkPin").toInt();
    if (server.hasArg("i2sLrcPin")) cfg.i2sLrcPin = server.arg("i2sLrcPin").toInt();
    if (server.hasArg("i2sDinPin")) cfg.i2sDinPin = server.arg("i2sDinPin").toInt();
    if (server.hasArg("audioVolPct")) cfg.audioVolPct = server.arg("audioVolPct").toInt();
    if (server.hasArg("volAlarmPct")) cfg.volAlarmPct = constrain(server.arg("volAlarmPct").toInt(), 0, 100);
    if (server.hasArg("volSysPct")) cfg.volSysPct = constrain(server.arg("volSysPct").toInt(), 0, 100);
    if (server.hasArg("volAiPct")) cfg.volAiPct = constrain(server.arg("volAiPct").toInt(), 0, 100);
    if (server.hasArg("volMusicPct")) cfg.volMusicPct = constrain(server.arg("volMusicPct").toInt(), 0, 100);
    if (server.hasArg("sdCsPin")) cfg.sdCsPin = server.arg("sdCsPin").toInt();
    if (server.hasArg("netWeatherSlideEnabled")) cfg.netWeatherSlideEnabled = (server.arg("netWeatherSlideEnabled") == "1");
    if (server.hasArg("radarMapBg")) cfg.radarMapBg = (server.arg("radarMapBg") == "1");
    if (server.hasArg("mqttMaxDistKm")) cfg.mqttMaxDistKm = constrain(server.arg("mqttMaxDistKm").toInt(), -1, 20000);
    if (server.hasArg("dtnKeepDays")) cfg.dtnKeepDays = constrain(server.arg("dtnKeepDays").toInt(), 0, 1095);
    if (server.hasArg("dtnAutoSyncMeet")) cfg.dtnAutoSyncMeet = (server.arg("dtnAutoSyncMeet") == "1");
    if (server.hasArg("mqtt2Enabled")) cfg.mqtt2Enabled = (server.arg("mqtt2Enabled") == "1");
    if (server.hasArg("mqtt2BridgeLora")) cfg.mqtt2BridgeLora = (server.arg("mqtt2BridgeLora") == "1");
    if (server.hasArg("mqtt2Server")) strlcpy(cfg.mqtt2Server, server.arg("mqtt2Server").c_str(), sizeof(cfg.mqtt2Server));
    if (server.hasArg("mqtt2Port")) cfg.mqtt2Port = server.arg("mqtt2Port").toInt();
    if (server.hasArg("mqtt2User")) strlcpy(cfg.mqtt2User, server.arg("mqtt2User").c_str(), sizeof(cfg.mqtt2User));
    if (server.hasArg("mqtt2Pass")) strlcpy(cfg.mqtt2Pass, server.arg("mqtt2Pass").c_str(), sizeof(cfg.mqtt2Pass));
    if (server.hasArg("mqtt2Topic")) strlcpy(cfg.mqtt2Topic, server.arg("mqtt2Topic").c_str(), sizeof(cfg.mqtt2Topic));
    if (server.hasArg("mqtt3Mode")) cfg.mqtt3Mode = server.arg("mqtt3Mode").toInt();
    if (server.hasArg("mqtt3BridgeLora")) cfg.mqtt3BridgeLora = (server.arg("mqtt3BridgeLora") == "1");
    if (server.hasArg("mqtt3FailoverPrimary")) cfg.mqtt3FailoverPrimary = (server.arg("mqtt3FailoverPrimary") == "1");
    if (server.hasArg("mqtt3Server")) strlcpy(cfg.mqtt3Server, server.arg("mqtt3Server").c_str(), sizeof(cfg.mqtt3Server));
    if (server.hasArg("mqtt3Port")) cfg.mqtt3Port = server.arg("mqtt3Port").toInt();
    if (server.hasArg("mqtt3User")) strlcpy(cfg.mqtt3User, server.arg("mqtt3User").c_str(), sizeof(cfg.mqtt3User));
    if (server.hasArg("mqtt3Pass")) strlcpy(cfg.mqtt3Pass, server.arg("mqtt3Pass").c_str(), sizeof(cfg.mqtt3Pass));
    if (server.hasArg("mqtt3Topic")) strlcpy(cfg.mqtt3Topic, server.arg("mqtt3Topic").c_str(), sizeof(cfg.mqtt3Topic));
    if (server.hasArg("wiredNetMode")) cfg.wiredNetMode = server.arg("wiredNetMode").toInt();
    if (server.hasArg("ethCsPin")) cfg.ethCsPin = server.arg("ethCsPin").toInt();
    if (server.hasArg("ethIntPin")) cfg.ethIntPin = server.arg("ethIntPin").toInt();
    if (server.hasArg("ethRstPin")) cfg.ethRstPin = server.arg("ethRstPin").toInt();
    if (server.hasArg("usbNetMode")) cfg.usbNetMode = server.arg("usbNetMode").toInt();
    if (server.hasArg("lora1ChipType")) { cfg.lora1ChipType = server.arg("lora1ChipType").toInt(); cfg.loraEnabled = (cfg.lora1ChipType > 0); }
    if (server.hasArg("lora2ChipType")) { cfg.lora2ChipType = server.arg("lora2ChipType").toInt(); cfg.lora2Enabled = (cfg.lora2ChipType > 0); }
    if (server.hasArg("lora2Role")) cfg.lora2Role = server.arg("lora2Role").toInt();
    if (server.hasArg("lora2Rebroadcast")) cfg.lora2Rebroadcast = server.arg("lora2Rebroadcast").toInt();
    if (server.hasArg("lora2BeaconSec")) cfg.lora2BeaconSec = server.arg("lora2BeaconSec").toInt();
    if (server.hasArg("lora2PosSec")) cfg.lora2PosSec = server.arg("lora2PosSec").toInt();
    if (server.hasArg("lora2TelMin")) cfg.lora2TelMin = server.arg("lora2TelMin").toInt();
    if (server.hasArg("lora2Enabled")) cfg.lora2Enabled = (server.arg("lora2Enabled") == "1");
    if (server.hasArg("lora2ChanName")) strlcpy(cfg.lora2ChanName, server.arg("lora2ChanName").c_str(), sizeof(cfg.lora2ChanName));
    if (server.hasArg("lora2ChanPsk")) strlcpy(cfg.lora2ChanPsk, server.arg("lora2ChanPsk").c_str(), sizeof(cfg.lora2ChanPsk));
    if (server.hasArg("lora2ChanUplink")) cfg.lora2ChanUplink = (server.arg("lora2ChanUplink") == "1");
    if (server.hasArg("lora2ChanDownlink")) cfg.lora2ChanDownlink = (server.arg("lora2ChanDownlink") == "1");
    if (server.hasArg("lora2OkToMqtt")) cfg.lora2OkToMqtt = (server.arg("lora2OkToMqtt") == "1");
    if (server.hasArg("lora2TxEnabled")) cfg.lora2TxEnabled = (server.arg("lora2TxEnabled") == "1");
    if (server.hasArg("lora2UseLdo")) cfg.lora2UseLdo = (server.arg("lora2UseLdo") == "1");
    if (server.hasArg("loraDualBridge")) cfg.loraDualBridge = (server.arg("loraDualBridge") == "1");
    if (server.hasArg("lora2ChipType")) cfg.lora2ChipType = server.arg("lora2ChipType").toInt();
    if (server.hasArg("lora2Freq")) { String f2 = server.arg("lora2Freq"); f2.replace(",", "."); cfg.lora2Freq = f2.toFloat(); }
    if (server.hasArg("lora2FreqOffset")) { String fo2 = server.arg("lora2FreqOffset"); fo2.replace(",", "."); cfg.lora2FreqOffset = fo2.toFloat(); }
    if (server.hasArg("lora2ChanNum")) cfg.lora2ChanNum = server.arg("lora2ChanNum").toInt();
    if (server.hasArg("lora2CustomModem")) cfg.lora2CustomModem = (server.arg("lora2CustomModem") == "1");
    if (server.hasArg("lora2ModemPreset")) cfg.lora2ModemPreset = server.arg("lora2ModemPreset").toInt();
    if (server.hasArg("lora2Bw")) cfg.lora2Bw = server.arg("lora2Bw").toFloat();
    if (server.hasArg("lora2Sf")) cfg.lora2Sf = server.arg("lora2Sf").toInt();
    if (server.hasArg("lora2Cr")) cfg.lora2Cr = server.arg("lora2Cr").toInt();
    if (server.hasArg("lora2TxPower")) cfg.lora2TxPower = server.arg("lora2TxPower").toInt();
    if (server.hasArg("lora2Tcxo")) cfg.lora2Tcxo = server.arg("lora2Tcxo").toInt();
    if (server.hasArg("lora2RxBoost")) cfg.lora2RxBoost = server.arg("lora2RxBoost").toInt();
    if (server.hasArg("lora2Ldro")) cfg.lora2Ldro = server.arg("lora2Ldro").toInt();
    if (server.hasArg("lora2CsPin")) cfg.lora2CsPin = server.arg("lora2CsPin").toInt();
    if (server.hasArg("lora2Dio1Pin")) cfg.lora2Dio1Pin = server.arg("lora2Dio1Pin").toInt();
    if (server.hasArg("lora2RstPin")) cfg.lora2RstPin = server.arg("lora2RstPin").toInt();
    if (server.hasArg("lora2BusyPin")) cfg.lora2BusyPin = server.arg("lora2BusyPin").toInt();
    if (server.hasArg("lora2SckPin")) cfg.lora2SckPin = server.arg("lora2SckPin").toInt();
    if (server.hasArg("lora2MisoPin")) cfg.lora2MisoPin = server.arg("lora2MisoPin").toInt();
    if (server.hasArg("lora2MosiPin")) cfg.lora2MosiPin = server.arg("lora2MosiPin").toInt();
    if (server.hasArg("lora2FemPwrPin")) cfg.lora2FemPwrPin = server.arg("lora2FemPwrPin").toInt();
    if (server.hasArg("lora2FemCsdPin")) cfg.lora2FemCsdPin = server.arg("lora2FemCsdPin").toInt();
    if (server.hasArg("lora2FemRxPin")) cfg.lora2FemRxPin = server.arg("lora2FemRxPin").toInt();
    if (server.hasArg("lora2FemTxPin")) cfg.lora2FemTxPin = server.arg("lora2FemTxPin").toInt();
    if (server.hasArg("analogClockScreenEnabled")) cfg.analogClockScreenEnabled = (server.arg("analogClockScreenEnabled") == "1");
    if (server.hasArg("analogSecHand")) cfg.analogSecHand = (server.arg("analogSecHand") == "1");
    if (server.hasArg("analogSkin")) cfg.analogSkin = server.arg("analogSkin").toInt();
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
    if (server.hasArg("hwPresetId")) strlcpy(cfg.hwPresetId, server.arg("hwPresetId").c_str(), sizeof(cfg.hwPresetId));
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
    if (server.hasArg("proxyRouteMask")) cfg.proxyRouteMask = server.arg("proxyRouteMask").toInt();
    for (int i = 0; i < 4; i++) {
      String is = String(i);
      if (server.hasArg("rx_ct_" + is)) cfg.radioEx[i].chipType = server.arg("rx_ct_" + is).toInt();
      if (server.hasArg("rx_tx_" + is)) cfg.radioEx[i].txEnabled = (server.arg("rx_tx_" + is) == "1");
      if (server.hasArg("rx_ld_" + is)) cfg.radioEx[i].useLdo = (server.arg("rx_ld_" + is) == "1");
      if (server.hasArg("rx_br_" + is)) cfg.radioEx[i].bridgeAll = (server.arg("rx_br_" + is) == "1");
      if (server.hasArg("rx_fq_" + is)) { String f = server.arg("rx_fq_" + is); f.replace(",", "."); cfg.radioEx[i].freq = f.toFloat(); }
      if (server.hasArg("rx_fo_" + is)) { String f = server.arg("rx_fo_" + is); f.replace(",", "."); cfg.radioEx[i].freqOffset = f.toFloat(); }
      if (server.hasArg("rx_cn_" + is)) cfg.radioEx[i].chanNum = server.arg("rx_cn_" + is).toInt();
      if (server.hasArg("rx_mp_" + is)) cfg.radioEx[i].modemPreset = server.arg("rx_mp_" + is).toInt();
      if (server.hasArg("rx_cm_" + is)) cfg.radioEx[i].customModem = (server.arg("rx_cm_" + is) == "1");
      if (server.hasArg("rx_bw_" + is)) cfg.radioEx[i].bw = server.arg("rx_bw_" + is).toFloat();
      if (server.hasArg("rx_sf_" + is)) cfg.radioEx[i].sf = server.arg("rx_sf_" + is).toInt();
      if (server.hasArg("rx_cr_" + is)) cfg.radioEx[i].cr = server.arg("rx_cr_" + is).toInt();
      if (server.hasArg("rx_pw_" + is)) cfg.radioEx[i].txPower = server.arg("rx_pw_" + is).toInt();
      if (server.hasArg("rx_tc_" + is)) cfg.radioEx[i].tcxo = server.arg("rx_tc_" + is).toInt();
      if (server.hasArg("rx_rb_" + is)) cfg.radioEx[i].rxBoost = server.arg("rx_rb_" + is).toInt();
      if (server.hasArg("rx_rl_" + is)) cfg.radioEx[i].role = server.arg("rx_rl_" + is).toInt();
      if (server.hasArg("rx_re_" + is)) cfg.radioEx[i].rebroadcast = server.arg("rx_re_" + is).toInt();
      if (server.hasArg("rx_bc_" + is)) cfg.radioEx[i].beaconSec = server.arg("rx_bc_" + is).toInt();
      if (server.hasArg("rx_ps_" + is)) cfg.radioEx[i].posSec = server.arg("rx_ps_" + is).toInt();
      if (server.hasArg("rx_tm_" + is)) cfg.radioEx[i].telMin = server.arg("rx_tm_" + is).toInt();
      if (server.hasArg("rx_nm_" + is)) strlcpy(cfg.radioEx[i].chanName, server.arg("rx_nm_" + is).c_str(), SZ_32);
      if (server.hasArg("rx_pk_" + is)) strlcpy(cfg.radioEx[i].chanPsk, server.arg("rx_pk_" + is).c_str(), SZ_64);
      if (server.hasArg("rx_up_" + is)) cfg.radioEx[i].chanUplink = (server.arg("rx_up_" + is) == "1");
      if (server.hasArg("rx_dn_" + is)) cfg.radioEx[i].chanDownlink = (server.arg("rx_dn_" + is) == "1");
      if (server.hasArg("rx_ok_" + is)) cfg.radioEx[i].okToMqtt = (server.arg("rx_ok_" + is) == "1");
      if (server.hasArg("rx_p1_" + is)) cfg.radioEx[i].csPin = server.arg("rx_p1_" + is).toInt();
      if (server.hasArg("rx_p2_" + is)) cfg.radioEx[i].dio1Pin = server.arg("rx_p2_" + is).toInt();
      if (server.hasArg("rx_p3_" + is)) cfg.radioEx[i].rstPin = server.arg("rx_p3_" + is).toInt();
      if (server.hasArg("rx_p4_" + is)) cfg.radioEx[i].busyPin = server.arg("rx_p4_" + is).toInt();
      if (server.hasArg("rx_p5_" + is)) cfg.radioEx[i].sckPin = server.arg("rx_p5_" + is).toInt();
      if (server.hasArg("rx_p6_" + is)) cfg.radioEx[i].misoPin = server.arg("rx_p6_" + is).toInt();
      if (server.hasArg("rx_p7_" + is)) cfg.radioEx[i].mosiPin = server.arg("rx_p7_" + is).toInt();
      if (server.hasArg("rx_f1_" + is)) cfg.radioEx[i].femPwrPin = server.arg("rx_f1_" + is).toInt();
      if (server.hasArg("rx_f2_" + is)) cfg.radioEx[i].femCsdPin = server.arg("rx_f2_" + is).toInt();
      if (server.hasArg("rx_f3_" + is)) cfg.radioEx[i].femRxPin = server.arg("rx_f3_" + is).toInt();
      if (server.hasArg("rx_f4_" + is)) cfg.radioEx[i].femTxPin = server.arg("rx_f4_" + is).toInt();
    }
    for (int i = 0; i < 10; i++) {
      String is = String(i);
      if (server.hasArg("bs_dt_" + is)) cfg.busSlot[i].devType = server.arg("bs_dt_" + is).toInt();
      if (server.hasArg("bs_bt_" + is)) cfg.busSlot[i].busType = server.arg("bs_bt_" + is).toInt();
      if (server.hasArg("bs_p1_" + is)) cfg.busSlot[i].pin1 = server.arg("bs_p1_" + is).toInt();
      if (server.hasArg("bs_p2_" + is)) cfg.busSlot[i].pin2 = server.arg("bs_p2_" + is).toInt();
      if (server.hasArg("bs_p3_" + is)) cfg.busSlot[i].pin3 = server.arg("bs_p3_" + is).toInt();
      if (server.hasArg("bs_p4_" + is)) cfg.busSlot[i].pin4 = server.arg("bs_p4_" + is).toInt();
      if (server.hasArg("bs_bd_" + is)) cfg.busSlot[i].baudOrAddr = server.arg("bs_bd_" + is).toInt();
      if (server.hasArg("bs_en_" + is)) cfg.busSlot[i].enabled = (server.arg("bs_en_" + is) == "1");
      if (server.hasArg("bs_lb_" + is)) strlcpy(cfg.busSlot[i].label, server.arg("bs_lb_" + is).c_str(), SZ_16);
    }
    for (int i = 0; i < 8; i++) {
      String is = String(i);
      if (server.hasArg("uh_dt_" + is)) cfg.usbHub[i].devType = server.arg("uh_dt_" + is).toInt();
      if (server.hasArg("uh_en_" + is)) cfg.usbHub[i].enabled = (server.arg("uh_en_" + is) == "1");
      if (server.hasArg("uh_lb_" + is)) strlcpy(cfg.usbHub[i].label, server.arg("uh_lb_" + is).c_str(), SZ_16);
    }
    for (int i = 0; i < 6; i++) {
      String is = String(i);
      if (server.hasArg("mcenc_" + is)) cfg.mqttCh[i].encEnabled = (server.arg("mcenc_" + is) == "1");
      if (server.hasArg("mcjsn_" + is)) cfg.mqttCh[i].jsonEnabled = (server.arg("mcjsn_" + is) == "1");
      if (server.hasArg("mctls_" + is)) cfg.mqttCh[i].tlsEnabled = (server.arg("mctls_" + is) == "1");
      if (server.hasArg("mcpxc_" + is)) cfg.mqttCh[i].proxyClient = (server.arg("mcpxc_" + is) == "1");
      if (i < 3) continue;
      if (server.hasArg("mcen_" + is)) cfg.mqttCh[i].enabled = (server.arg("mcen_" + is) == "1");
      if (server.hasArg("mcbr_" + is)) cfg.mqttCh[i].bridgeLora = (server.arg("mcbr_" + is) == "1");
      if (server.hasArg("mcpx_" + is)) cfg.mqttCh[i].useProxy = (server.arg("mcpx_" + is) == "1");
      if (server.hasArg("mcsv_" + is)) {
        String svTmp = server.arg("mcsv_" + is);
#undef server
        strlcpy(cfg.mqttCh[i].server, svTmp.c_str(), SZ_64);
#define server bodySrv
      }
      if (server.hasArg("mcpt_" + is)) cfg.mqttCh[i].port = server.arg("mcpt_" + is).toInt();
      if (server.hasArg("mcus_" + is)) strlcpy(cfg.mqttCh[i].user, server.arg("mcus_" + is).c_str(), SZ_32);
      if (server.hasArg("mcpw_" + is)) strlcpy(cfg.mqttCh[i].pass, server.arg("mcpw_" + is).c_str(), SZ_32);
      if (server.hasArg("mctp_" + is)) strlcpy(cfg.mqttCh[i].topic, server.arg("mctp_" + is).c_str(), SZ_64);
    }

    for (int i = 0; i < 8; i++) {
      String is = String(i);
      if (server.hasArg("rl_p" + is)) cfg.relayPins[i] = server.arg("rl_p" + is).toInt();
      if (server.hasArg("rl_n" + is)) strlcpy(cfg.relayNames[i], server.arg("rl_n" + is).c_str(), SZ_16);
      if (server.hasArg("rl_m" + is)) cfg.relayModes[i] = server.arg("rl_m" + is).toInt();
      if (server.hasArg("rl_i" + is)) cfg.relayInv[i] = (server.arg("rl_i" + is) == "1");
    }
    bool isBootLoad = (millis() < 10000UL);
    bool noReb = (server.arg("noreboot") == "1") || isBootLoad;
    #undef server
    if (!isBootLoad) {
      saveSelectedLoraIds();
      saveNodeDb(true);
      fs::FS* fs = getFlashFs();
      if (fs) {
        if (!fs->exists("/config")) fs->mkdir("/config");
        File cf = fs->open("/config/06_assistant_net.json", FILE_WRITE);
        if (cf) { cf.print(rawBody); cf.close(); }
        File cc = fs->open("/config/07_auto_bk.json", FILE_WRITE);
        if (cc) { cc.print("{}"); cc.close(); }
      }
    }

    if (noReb && !isBootLoad) {
      if (i2cMutex != nullptr) xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(100));
      initSensorsAndGps();
      if (intOled != nullptr && cfg.internalOledEnabled) {
        intOled->begin();
        intOled->enableUTF8Print();
        intOled->setPowerSave(0);
      }
      if (i2cMutex != nullptr) xSemaphoreGive(i2cMutex);
      applyDisplayBrightness();
      initNtpService();
      extern void wakeDisconnectedMqtt();
      wakeDisconnectedMqtt();
      if (cfg.proxyType > 0 && strlen(cfg.proxyHost) > 0) {
        addSysLog("PROXY", "Применено: " + String(cfg.proxyHost) + ":" + String(cfg.proxyPort) + " (маска=" + String(cfg.proxyRouteMask) + ")");
      }
    }
    rebuildCarousel();
    state.brightnessDirty = true;
    if (!noReb) state.rebootAtMs = millis() + 1200UL;
}

void registerExtraRoutes() {
  server.on("/api/tz", HTTP_GET, []() {
    if (server.hasArg("s")) {
      cfg.gmtOffsetSec = server.arg("s").toInt();
      applySystemTimezone();
      fs::FS* fs = getFlashFs();
      if (fs && fs->exists("/config/06_assistant_net.json")) {
        File fIn = fs->open("/config/06_assistant_net.json", FILE_READ);
        String js = fIn ? fIn.readString() : "";
        if (fIn) fIn.close();
        int idx = js.indexOf("\"gmtOffsetSec\":");
        if (idx >= 0) {
          int vStart = idx + 15;
          int vEnd = vStart;
          while (vEnd < (int)js.length() && js[vEnd] != ',' && js[vEnd] != '}') vEnd++;
          js = js.substring(0, vStart) + "\"" + String(cfg.gmtOffsetSec) + "\"" + js.substring(vEnd);
          File fOut = fs->open("/config/06_assistant_net.json", FILE_WRITE);
          if (fOut) { fOut.print(js); fOut.close(); }
        }
      }
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/cfg_backup", HTTP_GET, []() {
    fs::FS* fs = getFlashFs();
    if (fs && fs->exists("/config/06_assistant_net.json")) {
      File cf = fs->open("/config/06_assistant_net.json", FILE_READ);
      if (cf) { server.streamFile(cf, "application/json"); cf.close(); return; }
    }
    server.send(200, "application/json", "{}");
  });

  server.on("/api/mods", HTTP_GET, []() {
    if (server.hasArg("m")) { cfg.enabledModulesMask = server.arg("m").toInt(); saveConfig(); }
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/weather_src", HTTP_GET, []() {
    ensureDefaultWeatherSrc();
    String j = "[";
    for (size_t i = 0; i < state.weatherSrc.size(); i++) {
      if (i > 0) j += ",";
      const auto &w = state.weatherSrc[i];
      j += "{\"pr\":" + String(w.provider) + ",\"ct\":\"" + jsonEsc(w.city) + "\",\"ak\":\"" + jsonEsc(w.apiKey) + "\",\"lat\":" + String(w.lat, 5) + ",\"lon\":" + String(w.lon, 5) + ",\"gps\":" + String(w.useGps ? 1 : 0) + ",\"prx\":" + String(w.useProxy ? 1 : 0) + ",\"scr\":" + String(w.onScreen ? 1 : 0) + ",\"ok\":" + String(w.ok ? 1 : 0);
      if (!isnan(w.temp)) j += ",\"t\":" + String(w.temp, 1);
      if (!isnan(w.hum)) j += ",\"h\":" + String(w.hum, 0);
      if (!isnan(w.press)) j += ",\"p\":" + String(w.press, 0);
      if (!isnan(w.windSpd)) j += ",\"ws\":" + String(w.windSpd, 1);
      j += ",\"wd\":" + String(w.windDir) + ",\"wc\":" + String(w.wCode) + "}";
    }
    server.send(200, "application/json; charset=utf-8", j + "]");
  });
  server.on("/api/weather_src", HTTP_POST, []() {
    String b = server.arg("plain");
    state.weatherSrc.clear();
    int p = 0;
    auto gS = [&](const String &o, const char* k) -> String {
      String key = "\"" + String(k) + "\":\""; int i = o.indexOf(key); if (i < 0) return "";
      i += key.length(); int e = o.indexOf("\"", i); return (e > i) ? o.substring(i, e) : "";
    };
    auto gN = [&](const String &o, const char* k) -> double {
      String key = "\"" + String(k) + "\":"; int i = o.indexOf(key); if (i < 0) return 0.0;
      i += key.length(); String v = o.substring(i, i + 20); v.replace("\"", ""); v.replace(",", "."); v.trim();
      return atof(v.c_str());
    };
    while (p < (int)b.length() && state.weatherSrc.size() < 10) {
      int b1 = b.indexOf('{', p); if (b1 < 0) break;
      int b2 = b.indexOf('}', b1); if (b2 < 0) break;
      String o = b.substring(b1, b2 + 1); p = b2 + 1;
      WeatherSrcSlot ws;
      ws.provider = (uint8_t)gN(o, "pr");
      String ct = gS(o, "ct"); if (ct.length() > 0) strlcpy(ws.city, ct.c_str(), sizeof(ws.city));
      String ak = gS(o, "ak"); strlcpy(ws.apiKey, ak.c_str(), sizeof(ws.apiKey));
      ws.lat = gN(o, "lat"); ws.lon = gN(o, "lon");
      ws.useGps = ((int)gN(o, "gps") != 0);
      ws.useProxy = ((int)gN(o, "prx") != 0);
      ws.onScreen = ((int)gN(o, "scr") != 0);
      state.weatherSrc.push_back(ws);
    }
    ensureDefaultWeatherSrc(); saveWeatherSrcFile(); fetchInternetWeather(); rebuildCarousel();
    server.send(200, "text/plain", "OK");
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
    saveNodeDb(true);
    rebuildCarousel();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/add_node", HTTP_GET, []() {
    addManualLoraNode(server.arg("id"), server.arg("name"));
    saveNodeDb(true); rebuildCarousel();
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/ip_poll_cfg", HTTP_GET, []() {
    if (server.hasArg("en")) cfg.ipAutoPollEnabled = (server.arg("en") == "1");
    if (server.hasArg("min")) cfg.ipAutoPollMin = constrain(server.arg("min").toInt(), 1, 99);
    saveConfig();
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/ext_poll", HTTP_GET, []() {
    String ip = server.arg("ip");
    int minV = constrain(server.hasArg("min") ? server.arg("min").toInt() : cfg.ipAutoPollMin, 1, 99);
    bool isProbe = (server.arg("probe") == "1");
    bool hasQ = server.hasArg("q");
    server.send(200, "application/json; charset=utf-8", runSingleIpSensorPoll(ip, minV, isProbe, !isProbe || hasQ));
  });

  static uint32_t lastWantCfgId = 0;
  static bool fromRadioPending = false;
  server.on("/api/v1/toradio", HTTP_PUT, []() {
    String b = server.arg("plain");
    const uint8_t* u = (const uint8_t*)b.c_str(); size_t len = b.length(), i = 0;
    while (i < len) {
      uint32_t tag = pbReadVarint(u, len, i), f = tag >> 3, w = tag & 7;
      if (w == 0) { uint32_t v = pbReadVarint(u, len, i); if (f == 3) { lastWantCfgId = v; fromRadioPending = true; } }
      else if (w == 2) {
        uint32_t l = pbReadVarint(u, len, i);
        if (f == 1 && l > 4) fromRadioPending = true;
        i += l;
      } else if (w == 5) i += 4; else if (w == 1) i += 8; else break;
    }
    server.send(200, "application/x-protobuf", "");
  });
  server.on("/api/v1/fromradio", HTTP_GET, []() {
    if (!fromRadioPending) { server.send(200, "application/x-protobuf", ""); return; }
    fromRadioPending = false;
    uint8_t out[SZ_512]; int p = 0;
    uint32_t myN = getOwnNodeNum();
    uint8_t mi[8] = { 0x08 }; int mp = 1; pbWriteVarint(mi, mp, myN);
    out[p++] = 0x1A; out[p++] = mp; memcpy(&out[p], mi, mp); p += mp;
    uint8_t sub[SZ_64]; int s = 0;
    if (!isnan(state.homeTemp)) { sub[s++] = 0x0D; memcpy(&sub[s], &state.homeTemp, 4); s += 4; }
    if (!isnan(state.homeHum))  { sub[s++] = 0x15; memcpy(&sub[s], &state.homeHum, 4); s += 4; }
    if (!isnan(state.homePress)) { float hpa = state.homePress * 1.33322f; sub[s++] = 0x1D; memcpy(&sub[s], &hpa, 4); s += 4; }
    if (s > 0) {
      uint8_t tb[SZ_128]; int tp = 0; tb[tp++] = 0x1A; pbWriteVarint(tb, tp, s); memcpy(&tb[tp], sub, s); tp += s;
      uint8_t dt[SZ_128]; int dp = 0; dt[dp++] = 0x08; dt[dp++] = 67; dt[dp++] = 0x12; pbWriteVarint(dt, dp, tp); memcpy(&dt[dp], tb, tp); dp += tp;
      uint8_t pk[SZ_256]; int pp = 0; pk[pp++] = 0x0D; memcpy(&pk[pp], &myN, 4); pp += 4; pk[pp++] = 0x15; memcpy(&pk[pp], &myN, 4); pp += 4; pk[pp++] = 0x22; pbWriteVarint(pk, pp, dp); memcpy(&pk[pp], dt, dp); pp += dp;
      out[p++] = 0x12; pbWriteVarint(out, p, pp); memcpy(&out[p], pk, pp); p += pp;
    }
    if (lastWantCfgId > 0) { out[p++] = 0x38; pbWriteVarint(out, p, lastWantCfgId); }
    server.send(200, "application/x-protobuf", String((const char*)out, p));
  });
  server.on("/json/report", HTTP_GET, []() {
    String j = "{\"from\":" + String(getOwnNodeNum()) + ",\"type\":\"telemetry\",\"payload\":{";
    bool f = true;
    if (!isnan(state.homeTemp)) { j += "\"temperature\":" + String(state.homeTemp, 1); f = false; }
    if (!isnan(state.homeHum)) { j += String(f ? "" : ",") + "\"relative_humidity\":" + String(state.homeHum, 0); f = false; }
    if (!isnan(state.homePress)) { j += String(f ? "" : ",") + "\"barometric_pressure\":" + String(state.homePress * 1.33322f, 1); f = false; }
    if (state.batPct >= 0) { j += String(f ? "" : ",") + "\"battery_level\":" + String(state.batPct); }
    server.send(200, "application/json", j + "}}");
  });
  server.on("/json/nodes", HTTP_GET, []() {
    String j = "{\"nodes\":[";
    for (size_t i = 0; i < state.loraNodes.size(); i++) {
      if (i > 0) j += ",";
      const auto &n = state.loraNodes[i];
      j += "{\"id\":\"" + jsonEsc(n.id) + "\",\"shortName\":\"" + jsonEsc(n.shortName) + "\",\"longName\":\"" + jsonEsc(n.longName) + "\",\"role\":" + String(n.role) + "}";
    }
    server.send(200, "application/json", j + "]}");
  });

  server.on("/api/node_del", HTTP_GET, []() {
    String id = server.arg("id"); id.trim();
    for (auto it = state.loraNodes.begin(); it != state.loraNodes.end(); ) {
      if (it->id == id) it = state.loraNodes.erase(it); else ++it;
    }
    saveSelectedLoraIds(); saveNodeDb(true); rebuildCarousel();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/purge_mqtt_nodes", HTTP_GET, []() {
    for (auto it = state.loraNodes.begin(); it != state.loraNodes.end(); ) {
      bool isPureMqttOrImp = (it->via == "MQTT" || it->via == "MQTT2" || it->via == "MQTT3" || it->via == "IMPORT" || it->isImported);
      if (isPureMqttOrImp && !it->isFavorite && !it->selectedForScreen) {
        it = state.loraNodes.erase(it);
      } else {
        ++it;
      }
    }
    saveNodeDb(true); rebuildCarousel();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/nodedb_import", HTTP_POST, []() {
    String body = server.arg("plain");
    int p = 0;
    auto gS = [&](const String &obj, const char* k) -> String {
      String key = "\"" + String(k) + "\":\""; int i = obj.indexOf(key); if (i < 0) return "";
      i += key.length(); int e = obj.indexOf("\"", i); return (e > i) ? obj.substring(i, e) : "";
    };
    auto gN = [&](const String &obj, const char* k) -> double {
      String key = "\"" + String(k) + "\":"; int i = obj.indexOf(key); if (i < 0) return 0.0;
      i += key.length(); return atof(obj.substring(i, i + 20).c_str());
    };
    while (p < (int)body.length()) {
      int b1 = body.indexOf('{', p); if (b1 < 0) break;
      int b2 = body.indexOf('}', b1); if (b2 < 0) break;
      String obj = body.substring(b1, b2 + 1); p = b2 + 1;
      String id = gS(obj, "id"); if (id.length() < 2 || id == getOwnNodeId()) continue;
      String sn = gS(obj, "sn"), ln = gS(obj, "ln"), al = gS(obj, "al"), nt = gS(obj, "nt"), via = gS(obj, "via");
      double lat = gN(obj, "lat"), lon = gN(obj, "lon");
      time_t actLoc = getActiveLocalTime();
      time_t nowUtc = (actLoc > 0) ? (actLoc - cfg.gmtOffsetSec) : time(nullptr);
      uint32_t impTs = (nowUtc > 1700000000L) ? (uint32_t)nowUtc : (server.hasArg("ts") ? (uint32_t)server.arg("ts").toInt() : 0);
      auto gOpt = [&](const String &obj, const char* k) -> float {
        String key = "\"" + String(k) + "\":"; int i = obj.indexOf(key); if (i < 0) return NAN;
        i += key.length(); String sub = obj.substring(i, i + 16); sub.trim();
        if (sub.startsWith("null") || sub.length() == 0) return NAN;
        return atof(sub.c_str());
      };
      bool isLiveIp = ((int)gN(obj, "live") == 1);
      float tV = gOpt(obj, "t"), hV = gOpt(obj, "h"), pV = gOpt(obj, "p"), wV = gOpt(obj, "w"), lV = gOpt(obj, "l");
      upsertLoraNode(id, sn, via.length() > 0 ? via : "IMPORT", tV, hV, pV, 0, 0.0f, ln, sn.length() == 0, wV, lV);
      for (auto &n : state.loraNodes) {
        if (n.id == id) {
          if (!isLiveIp) { n.isImported = true; if (impTs > 1700000000UL) n.lastSeenEpoch = impTs; }
          if (fabs(lat) > 0.1 || fabs(lon) > 0.1) { n.lat = lat; n.lon = lon; }
          if (sn.length() > 0) n.shortName = utf8Trunc4(sn);
          if (ln.length() > 0) n.longName = ln;
          if (al.length() > 0) n.aliasName = al;
          if (nt.length() > 0) n.note = nt;
          int bV = (int)gN(obj, "bat"); float bvV = gOpt(obj, "bv");
          if (bV >= 0) n.batPct = bV; if (!isnan(bvV) && bvV > 0.1f) n.batVolts = bvV;
          uint8_t rl = (uint8_t)gN(obj, "rl"), hw = (uint8_t)gN(obj, "hw");
          if (rl > 0) n.role = rl; if (hw > 0) n.hwModel = hw;
          if (isLiveIp) {
            prefs.begin("mesh_nodes", true);
            String exSn = prefs.getString(nvsNodeKey("sn_", id).c_str(), "");
            String exAl = prefs.getString(nvsNodeKey("al_", id).c_str(), "");
            uint8_t exRl = prefs.getUChar(nvsNodeKey("rl_", id).c_str(), 0);
            prefs.end();
            if (sn.length() == 0 && exSn.length() > 0) n.shortName = utf8Trunc4(exSn);
            if (al.length() == 0 && exAl.length() > 0) n.aliasName = exAl;
            if (exRl > 0) n.role = exRl;
            prefs.begin("mesh_nodes", false);
            if (n.shortName.length() > 0) prefs.putString(nvsNodeKey("sn_", id).c_str(), n.shortName);
            if (n.longName.length() > 0) prefs.putString(nvsNodeKey("ln_", id).c_str(), n.longName);
            if (n.aliasName.length() > 0) prefs.putString(nvsNodeKey("al_", id).c_str(), n.aliasName);
            if (n.note.length() > 0) prefs.putString(nvsNodeKey("nt_", id).c_str(), n.note);
            prefs.putUChar(nvsNodeKey("rl_", id).c_str(), n.role);
            prefs.end();
          }
          String pkS = gS(obj, "pk"); size_t dL = 0;
          if (pkS.length() >= 40 && mbedtls_base64_decode(n.pubKey, SZ_32, &dL, (const uint8_t*)pkS.c_str(), pkS.length()) == 0 && dL == SZ_32) n.hasPubKey = true;
          break;
        }
      }
    }
    saveNodeDb(true); rebuildCarousel();
    server.send(200, "text/plain", "OK");
  });

  server.on("/api/chat", HTTP_GET, []() {
    String mode = server.arg("mode");
    String msg = server.arg("msg");
    String toId = (server.hasArg("to") && server.arg("to").length() > 0) ? server.arg("to") : String("broadcast");
    if (msg.length() > 0) {
      addChatMessage("ВЫ", msg, false, 0, toId);
      if (mode == "ai") askKoboldAi(msg);
      else sendLoraTextMessage(msg, toId);
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/chat_op", HTTP_GET, []() {
    String op = server.arg("op");
    uint32_t id = (uint32_t)strtoul(server.arg("id").c_str(), nullptr, 10);
    if (op == "del" && id > 0) {
      for (auto it = state.chatHistory.begin(); it != state.chatHistory.end(); ) {
        if (it->msgId == id) it = state.chatHistory.erase(it); else ++it;
      }
    } else if (op == "react" && id > 0) {
      String em = server.arg("em"), toId = server.hasArg("to") ? server.arg("to") : String("broadcast");
      addChatReaction(id, em);
      sendLoraTextMessage(em, toId, id, true);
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
  server.on("/api/dial_bg", HTTP_POST, []() {
    String hx = server.arg("plain");
    fs::FS* fs = getFlashFs();
    if (hx.length() >= 23040 && fs) {
      if (!fs->exists("/faces")) fs->mkdir("/faces");
      File bf = fs->open("/faces/dial_bg.bin", FILE_WRITE);
      if (bf) {
        size_t bLen = hx.length() / 2;
        for (size_t i = 0; i < bLen; i++) {
          uint8_t b = (uint8_t)strtoul(hx.substring(i * 2, i * 2 + 2).c_str(), nullptr, 16);
          bf.write(&b, 1);
        }
        bf.close();
      }
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/map_tile", HTTP_POST, []() {
    String hx = server.arg("plain");
    fs::FS* fs = getFlashFs();
    if (hx.length() >= 736 && fs) {
      if (!fs->exists("/maps")) fs->mkdir("/maps");
      File mf = fs->open("/maps/tile.bin", FILE_WRITE);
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
    if (server.hasArg("zm")) cfg.mapSnapZoom = server.arg("zm").toInt();
    saveConfig(); server.send(200, "text/plain", "OK");
  });
  server.on("/api/manual_mode", HTTP_GET, []() {
    if (server.hasArg("v")) cfg.manualCarousel = (server.arg("v") == "1");
    if (server.hasArg("c")) cfg.manualClockMode = (server.arg("c") == "1");
    if (server.hasArg("r")) cfg.manualClockRetMin = constrain(server.arg("r").toInt(), 1, 9);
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
  server.on("/api/spool_repost", HTTP_GET, []() {
    String drv = server.arg("drv"), fn = server.arg("f"), ch = server.arg("ch");
    int targetIdx = server.arg("idx").toInt();
    if (!fn.startsWith("/")) fn = "/" + fn;
    fs::FS *fs = getDiskFs(drv);
    if (!fs || !fs->exists(fn)) { server.send(404, "text/plain; charset=utf-8", "Файл не найден"); return; }
    File f = fs->open(fn, FILE_READ);
    std::vector<String> lines; int cur = 0; bool ok = false;
    while (f && f.available()) {
      String ln = f.readStringUntil('\n'); ln.trim();
      if (!ln.startsWith("{")) continue;
      if (cur == targetIdx) {
        auto gS = [&](const char* k) -> String {
          String key = "\"" + String(k) + "\":\""; int i = ln.indexOf(key); if (i < 0) return "";
          i += key.length(); int e = ln.indexOf("\"", i); return (e > i) ? ln.substring(i, e) : "";
        };
        int ti = ln.indexOf("\"ts\":"); uint32_t ts = (ti > 0) ? (uint32_t)ln.substring(ti + 5).toInt() : 0;
        String origDt = (ts > 1700000000UL) ? formatTimeHMS((time_t)ts + cfg.gmtOffsetSec) : "";
        String txt = gS("txt"), from = gS("from"), to = gS("to"), b64 = gS("b64");
        if (ch == "lora" && txt.length() > 0) {
          String air = "[" + origDt + " " + from + "] " + txt;
          sendLoraTextMessage(air, (to.startsWith("!") && to != getOwnNodeId()) ? to : "broadcast");
          ln.replace("\"sl\":0", "\"sl\":1"); ok = true;
        } else if ((ch == "mq1" || ch == "mq2" || ch == "mq3") && b64.length() > 8) {
          uint8_t raw[SZ_256]; size_t rLen = 0;
          if (mbedtls_base64_decode(raw, sizeof(raw), &rLen, (const uint8_t*)b64.c_str(), b64.length()) == 0 && rLen > 0) {
            String chName = (strlen(cfg.loraChanName) > 0) ? String(cfg.loraChanName) : String("LongFast");
            String subT = "2/e/" + chName + "/" + getOwnNodeId();
            if (ch == "mq1" && mqttPublishRawTo(mqttNetClient, cfg.mqttTopic, subT, raw, rLen)) { ln.replace("\"s1\":0", "\"s1\":1"); ok = true; }
            if (ch == "mq2" && mqttPublishRawTo(mqttNetClient2, cfg.mqtt2Topic, subT, raw, rLen)) { ln.replace("\"s2\":0", "\"s2\":1"); ok = true; }
            if (ch == "mq3" && cfg.mqtt3Mode == 1 && mqttPublishRawTo(mqttNetClient3, cfg.mqtt3Topic, subT, raw, rLen)) { ln.replace("\"s3\":0", "\"s3\":1"); ok = true; }
            if (ch == "mq3" && localMqttSrvStarted) { publishToLocalBrokerClients(String(cfg.mqttTopic) + "/" + subT, raw, rLen); ln.replace("\"s3\":0", "\"s3\":1"); ok = true; }
          }
        }
        int ri = ln.indexOf("\"rep\":");
        if (ok && ri > 0) {
          int oldRep = ln.substring(ri + 6).toInt();
          ln = ln.substring(0, ri + 6) + String(oldRep + 1) + "}";
        }
      }
      lines.push_back(ln); cur++;
    }
    if (f) f.close();
    if (ok) {
      File fw = fs->open(fn, FILE_WRITE);
      if (fw) { for (const auto &l : lines) fw.println(l); fw.close(); }
    }
    server.send(200, "text/plain; charset=utf-8", ok ? "Повторно отправлено!" : "Канал оффлайн или пакет пуст");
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
        prefs.begin("mesh_nodes", false);
        if (server.hasArg("sn") && server.arg("sn").length() > 0) { n.shortName = utf8Trunc4(server.arg("sn")); prefs.putString(nvsNodeKey("sn_", id).c_str(), n.shortName); }
        if (server.hasArg("alias")) { n.aliasName = server.arg("alias"); if (n.via == "IP") n.longName = n.aliasName; prefs.putString(nvsNodeKey("al_", id).c_str(), n.aliasName); }
        if (server.hasArg("rl")) n.role = server.arg("rl").toInt();
        prefs.putUChar(nvsNodeKey("rl_", id).c_str(), n.role);
        if (server.hasArg("note")) { n.note = server.arg("note").substring(0, 255); prefs.putString(("nt_" + id).c_str(), n.note); }
        if (server.hasArg("zn")) { n.zoneTag = server.arg("zn").toInt(); prefs.putUChar(("zn_" + id).c_str(), n.zoneTag); }
        if (server.hasArg("br")) { n.bridgeMode = server.arg("br").toInt(); prefs.putUChar(("br_" + id).c_str(), n.bridgeMode); }
        if (server.hasArg("fav")) { n.isFavorite = (server.arg("fav") == "1"); prefs.putBool(("fv_" + id).c_str(), n.isFavorite); }
        if (server.hasArg("mut")) { n.isMuted = (server.arg("mut") == "1"); prefs.putBool(("mt_" + id).c_str(), n.isMuted); }
        if (server.hasArg("ign")) { n.isIgnored = (server.arg("ign") == "1"); prefs.putBool(("ig_" + id).c_str(), n.isIgnored); }
        prefs.end();
        saveNodeDb(true); rebuildCarousel();
      }
    }
    server.send(200, "text/plain", "OK");
  });

  server.begin();

}
void handleWebServer() {
  server.handleClient();
}
#endif

