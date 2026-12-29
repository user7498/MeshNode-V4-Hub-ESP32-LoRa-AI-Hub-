#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
MeshNTP Station — Модульный конфигуратор и прекомпилятор сборки (config_builder.py)
Запуск: python config_builder.py
"""
import os, re, sys, json, shutil, subprocess, webbrowser
from http.server import HTTPServer, BaseHTTPRequestHandler

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
SRC_DIR = os.path.join(BASE_DIR, "MeshNTP_Station")
BUILD_DIR = os.path.join(BASE_DIR, "builds", "MeshNTP_Station")
PROFILES_FILE = os.path.join(BASE_DIR, "user_profiles.json")

BOARDS_DB = [
    {"id": "s3_v43", "grp": "ESP32-S3", "name": "Heltec LoRa 32 V4.2 / V4.3 (S3R2, 16MB+2MB PSRAM)", "arch": "ESP32-S3", "cores": "2 ядра 240МГц", "flash_kb": 16384, "ram_kb": 512, "psram_kb": 2048, "wifi": True, "ble": True, "fqbn": "esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9_16MB,PSRAM=enabled,USBMode=hwcdc,CDCOnBoot=cdc,FlashMode=qio,UploadSpeed=921600"},
(S3R2, 16MB+2MB PSRAM)", "arch": "ESP32-S3", "cores": "2 ядра 240МГц", "flash_kb": 16384, "ram_kb": 512, "psram_kb": 2048, "wifi": True, "ble": True, "fqbn": "esp32:esp32:heltec_wifi_lora_32_V3"},
    {"id": "s3_v3", "grp": "ESP32-S3", "name": "Heltec LoRa 32 V3 (S3FN8, 8MB, без PSRAM)", "arch": "ESP32-S3", "cores": "2 ядра 240МГц", "flash_kb": 8192, "ram_kb": 512, "psram_kb": 0, "wifi": True, "ble": True, "fqbn": "esp32:esp32:heltec_wifi_lora_32_V3"},
    {"id": "s3_n8", "grp": "ESP32-S3", "name": "ESP32-S3 N8 (8MB Flash, без PSRAM)", "arch": "ESP32-S3", "cores": "2 ядра 240МГц", "flash_kb": 8192, "ram_kb": 512, "psram_kb": 0, "wifi": True, "ble": True, "fqbn": "esp32:esp32:esp32s3"},
    {"id": "s3_n16r2", "grp": "ESP32-S3", "name": "ESP32-S3 N16R2 (16MB Flash + 2MB Quad PSRAM)", "arch": "ESP32-S3", "cores": "2 ядра 240МГц", "flash_kb": 16384, "ram_kb": 512, "psram_kb": 2048, "wifi": True, "ble": True, "fqbn": "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=enabled"},
    {"id": "s3_n16r8", "grp": "ESP32-S3", "name": "ESP32-S3 N16R8 (16MB Flash + 8MB OPI PSRAM)", "arch": "ESP32-S3", "cores": "2 ядра 240МГц", "flash_kb": 16384, "ram_kb": 512, "psram_kb": 8192, "wifi": True, "ble": True, "fqbn": "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi"},
    {"id": "p4_std", "grp": "ESP32-P4", "name": "ESP32-P4 (Dual RISC-V 400МГц + 32MB PSRAM, без Wi-Fi)", "arch": "ESP32-P4", "cores": "2 ядра 400МГц", "flash_kb": 16384, "ram_kb": 768, "psram_kb": 32768, "wifi": False, "ble": False, "fqbn": "esp32:esp32:esp32p4"},
    {"id": "c3_mini", "grp": "ESP32-C3/C6/H2", "name": "ESP32-C3 SuperMini / Mini (4MB, без PSRAM)", "arch": "ESP32-C3", "cores": "1 ядро 160МГц", "flash_kb": 4096, "ram_kb": 400, "psram_kb": 0, "wifi": True, "ble": True, "fqbn": "esp32:esp32:esp32c3"},
    {"id": "c6_mini", "grp": "ESP32-C3/C6/H2", "name": "ESP32-C6 DevKit / SuperMini (4MB, Wi-Fi 6 + BLE)", "arch": "ESP32-C6", "cores": "1 ядро 160МГц", "flash_kb": 4096, "ram_kb": 512, "psram_kb": 0, "wifi": True, "ble": True, "fqbn": "esp32:esp32:esp32c6"},
    {"id": "h2_std", "grp": "ESP32-C3/C6/H2", "name": "ESP32-H2 (4MB, без Wi-Fi — BLE + Thread + LoRa)", "arch": "ESP32-H2", "cores": "1 ядро 96МГц", "flash_kb": 4096, "ram_kb": 320, "psram_kb": 0, "wifi": False, "ble": True, "fqbn": "esp32:esp32:esp32h2"},
    {"id": "s2_mini", "grp": "ESP32-S2", "name": "ESP32-S2 Mini / FN4R2 (4MB + 2MB PSRAM, без BLE)", "arch": "ESP32-S2", "cores": "1 ядро 240МГц", "flash_kb": 4096, "ram_kb": 320, "psram_kb": 2048, "wifi": True, "ble": False, "fqbn": "esp32:esp32:esp32s2"},
    {"id": "esp32_uno", "grp": "ESP32 Classic", "name": "ESP32 UNO D1 R32 (4MB, форм-фактор UNO)", "arch": "ESP32", "cores": "2 ядра 240МГц", "flash_kb": 4096, "ram_kb": 520, "psram_kb": 0, "wifi": True, "ble": True, "fqbn": "esp32:esp32:esp32"},
    {"id": "esp32_wroom", "grp": "ESP32 Classic", "name": "ESP32-WROOM-32 / DevKit V1 (4MB, без PSRAM)", "arch": "ESP32", "cores": "2 ядра 240МГц", "flash_kb": 4096, "ram_kb": 520, "psram_kb": 0, "wifi": True, "ble": True, "fqbn": "esp32:esp32:esp32"},
    {"id": "esp32_wrover", "grp": "ESP32 Classic", "name": "ESP32-WROVER / IE (8MB/16MB + 4MB PSRAM)", "arch": "ESP32", "cores": "2 ядра 240МГц", "flash_kb": 8192, "ram_kb": 520, "psram_kb": 4096, "wifi": True, "ble": True, "fqbn": "esp32:esp32:esp32wrover"},
    {"id": "esp8266_usb", "grp": "ESP8266", "name": "ESP8266 Micro-USB CH340 Wi-Fi / NodeMCU (4MB)", "arch": "ESP8266", "cores": "1 ядро 80МГц", "flash_kb": 4096, "ram_kb": 80, "psram_kb": 0, "wifi": True, "ble": False, "fqbn": "esp8266:esp8266:nodemcuv2"},
    {"id": "esp8266_12", "grp": "ESP8266", "name": "ESP8266 ESP-12E / ESP-12F (4MB, модуль)", "arch": "ESP8266", "cores": "1 ядро 80МГц", "flash_kb": 4096, "ram_kb": 80, "psram_kb": 0, "wifi": True, "ble": False, "fqbn": "esp8266:esp8266:generic"},
    {"id": "nrf52840", "grp": "nRF52", "name": "nRF52840 ProMicro / Nice!Nano (1MB Flash, BLE)", "arch": "nRF52840", "cores": "1 ядро 64МГц", "flash_kb": 1024, "ram_kb": 256, "psram_kb": 0, "wifi": False, "ble": True, "fqbn": "adafruit:nrf52:feather52840"},
    {"id": "rp2040_pico", "grp": "Raspberry Pi", "name": "Pico Board RP2040 (2MB Flash, без Wi-Fi/BLE)", "arch": "RP2040", "cores": "2 ядра 133МГц", "flash_kb": 2048, "ram_kb": 264, "psram_kb": 0, "wifi": False, "ble": False, "fqbn": "rp2040:rp2040:rpipico"},
    {"id": "rp2040_picow", "grp": "Raspberry Pi", "name": "Raspberry Pi Pico W / Pico 2W (Wi-Fi + BLE)", "arch": "RP2040-W", "cores": "2 ядра 133МГц", "flash_kb": 2048, "ram_kb": 264, "psram_kb": 0, "wifi": True, "ble": True, "fqbn": "rp2040:rp2040:rpipicow"},
    {"id": "stm32_f103", "grp": "ARM STM32", "name": "STM32F103C8T6 BluePill (64KB Flash, 20KB RAM)", "arch": "STM32F1", "cores": "1 ядро 72МГц", "flash_kb": 64, "ram_kb": 20, "psram_kb": 0, "wifi": False, "ble": False, "fqbn": "STMicroelectronics:stm32:GenF1"},
    {"id": "stm32_f411", "grp": "ARM STM32", "name": "STM32F401 / STM32F411 BlackPill (512KB, 128KB RAM)", "arch": "STM32F4", "cores": "1 ядро 100МГц", "flash_kb": 512, "ram_kb": 128, "psram_kb": 0, "wifi": False, "ble": False, "fqbn": "STMicroelectronics:stm32:GenF4"},
    {"id": "avr_uno", "grp": "Arduino AVR", "name": "A000066 Arduino UNO R3 (ATmega328P, Сателлит)", "arch": "AVR", "cores": "1 ядро 16МГц", "flash_kb": 32, "ram_kb": 2, "psram_kb": 0, "wifi": False, "ble": False, "fqbn": "arduino:avr:uno"},
    {"id": "avr_nano", "grp": "Arduino AVR", "name": "Nano v3.0 ATmega328PB CH340C (Сателлит)", "arch": "AVR", "cores": "1 ядро 16МГц", "flash_kb": 32, "ram_kb": 2, "psram_kb": 0, "wifi": False, "ble": False, "fqbn": "arduino:avr:nano"}
]

def detect_usb_hardware():
    info = {"found": False, "port": "", "chip": "Не обнаружено", "board_id": "s3_v43", "details": "Подключите плату по USB или выберите вручную"}
    ports = []
    try:
        import serial.tools.list_ports
        for p in serial.tools.list_ports.comports():
            ports.append((p.device, p.description or "", p.vid or 0, p.pid or 0))
    except Exception:
        if os.name == "nt":
            for i in range(1, 25): ports.append((f"COM{i}", "", 0, 0))
    if not any(p[1] for p in ports) and os.name == "nt":
        try:
            ps = subprocess.run(
                ["powershell", "-NoProfile", "-Command", "Get-PnpDevice -Class Ports -Status OK | Select-Object FriendlyName,InstanceId | ConvertTo-Json"],
                capture_output=True, text=True, timeout=4
            )
            if ps.stdout.strip():
                items = json.loads(ps.stdout)
                if isinstance(items, dict): items = [items]
                ports = []
                for it in items:
                    fn = str(it.get("FriendlyName", ""))
                    iid = str(it.get("InstanceId", ""))
                    m_c = re.search(r"\((COM\d+)\)", fn)
                    m_v = re.search(r"VID_([0-9A-Fa-f]{4})", iid)
                    m_p = re.search(r"PID_([0-9A-Fa-f]{4})", iid)
                    ports.append((m_c.group(1) if m_c else "COM?", fn, int(m_v.group(1), 16) if m_v else 0, int(m_p.group(1), 16) if m_p else 0))
        except Exception:
            pass
    for dev, desc, vid, pid in ports:
        d_low = desc.lower()
        if desc and any(k in d_low for k in ["ch340", "ch343", "ch9102", "cp210", "ft232", "usb", "serial", "jtag", "pico", "nrf", "stm", "arduino", "esp"]):
            bid = "s3_v43"
            if vid == 0x2E8A or "pico" in d_low: bid = "rp2040_picow"
            elif vid == 0x239A or "nrf" in d_low: bid = "nrf52840"
            elif vid == 0x0483 or "stm" in d_low: bid = "stm32_f411"
            elif vid == 0x2341 or "arduino" in d_low: bid = "avr_uno"
            elif vid == 0x303A: bid = "s3_v43"
            info.update({"found": True, "port": dev, "chip": desc, "board_id": bid, "details": f"Найдено: {desc} | VID:{vid:04X} PID:{pid:04X}"})
            break

    for mod in [[sys.executable, "-m", "esptool"], ["esptool.py"], ["esptool"]]:
        try:
            res = subprocess.run(mod + ["flash-id"], capture_output=True, text=True, timeout=7)
            out = (res.stdout or "") + (res.stderr or "")
            if "Detecting chip type..." in out:
                m_port = re.search(r"Serial port (\S+)", out)
                m_chip = re.search(r"Chip is ([^\r\n]+)", out)
                m_mac = re.search(r"MAC:\s*([0-9a-fA-F:]{17})", out)
                m_fl = re.search(r"Detected flash size:\s*(\d+)MB", out)
                m_ps = re.search(r"PSRAM\s*(\d+)MB", out)
                chip_s = m_chip.group(1).strip() if m_chip else "ESP32"
                mac_s = m_mac.group(1).lower() if m_mac else ""
                short_id = "".join(mac_s.split(":")[4:6]) if mac_s else ""
                fl_mb = int(m_fl.group(1)) if m_fl else 0
                ps_mb = int(m_ps.group(1)) if m_ps else (2 if "PSRAM" in out else 0)
                if "ESP32-S3" in chip_s:
                    bid = "s3_v43" if (fl_mb >= 16 or ps_mb > 0) else "s3_v3"
                else:
                    bid = "c3_mini" if "ESP32-C3" in chip_s else ("c6_mini" if "ESP32-C6" in chip_s else ("s2_mini" if "ESP32-S2" in chip_s else ("esp8266_usb" if "ESP8266" in chip_s else "esp32_wroom")))
                det = f"{chip_s} | Flash: {fl_mb}MB | PSRAM: {ps_mb}MB" + (f" | Узел: {short_id} ({mac_s})" if short_id else "")
                info.update({"found": True, "port": m_port.group(1) if m_port else info["port"], "chip": chip_s, "board_id": bid, "mac": mac_s, "short_id": short_id, "details": det})
                break
        except Exception:
            continue
    return info
    return info

def generate_build(cfg):
    os.makedirs(BUILD_DIR, exist_ok=True)
    b = next((x for x in BOARDS_DB if x["id"] == cfg.get("board_id")), BOARDS_DB[0])
    r = cfg.get("roles", {})
    has_wifi = 1 if (b["wifi"] and (r.get("sensor") or r.get("clock") or r.get("ai") or r.get("lora"))) else 0
    has_ble = 1 if (b["ble"] and (r.get("sensor") or r.get("lora") or r.get("sec"))) else 0
    is_lite = 1 if (cfg.get("web_lite") or (b["psram_kb"] == 0 and b["ram_kb"] <= 400)) else 0

    hdr = [
        "// АВТОМАТИЧЕСКИ СГЕНЕРИРОВАНО config_builder.py",
        "#ifndef BUILD_PROFILE_H",
        "#define BUILD_PROFILE_H",
        f'#define TARGET_BOARD_ID   "{b["id"]}"',
        f'#define TARGET_BOARD_NAME "{b["name"]}"',
        f'#define TARGET_ARCH       "{b["arch"]}"',
        f"#define HAS_HW_WIFI       {has_wifi}",
        f"#define HAS_HW_BLE        {has_ble}",
        f"#define HAS_PSRAM_MEM     {1 if b['psram_kb'] > 0 else 0}",
        f"#define WEB_PORTAL_LITE   {is_lite}",
        f"#define MOD_SENSOR_BUS    {1 if r.get('sensor') else 0}",
        f"#define MOD_LORA_MESH     {1 if r.get('lora') else 0}",
        f"#define MOD_LORA_COUNT    {int(cfg.get('lora_cnt', 1)) if r.get('lora') else 0}",
        f"#define MOD_MQTT_COUNT    {int(cfg.get('mqtt_cnt', 1))}",
        f'#define MOD_LORA1_PROTO   "{cfg.get("lora_proto_1", "meshtastic")}"',
        f'#define MOD_LORA1_PROFILE "{cfg.get("lora_profile_1", "client")}"',
        f'#define MOD_LORA2_PROTO   "{cfg.get("lora_proto_2", "kiss")}"',
        f'#define MOD_LORA2_PROFILE "{cfg.get("lora_profile_2", "router")}"',
        f'#define MOD_LORA3_PROTO   "{cfg.get("lora_proto_3", "raw_sens")}"',
        f'#define MOD_LORA3_PROFILE "{cfg.get("lora_profile_3", "client")}"',
        f'#define MOD_LORA4_PROTO   "{cfg.get("lora_proto_4", "reticulum")}"',
        f'#define MOD_LORA4_PROFILE "{cfg.get("lora_profile_4", "router")}"',
        f"#define MOD_ROBOT_32CH    {1 if r.get('robot') else 0}",
        f"#define MOD_CLOCK_METEO   {1 if r.get('clock') else 0}",
        f"#define MOD_ANIM_PACK     {1 if (r.get('clock') and cfg.get('anim_pack', True)) else 0}",
        f"#define MOD_AI_FACE       {1 if r.get('ai') else 0}",
        f"#define MOD_SPEC_CAR      {1 if r.get('car') else 0}",
        f"#define MOD_SPEC_ALARM    {1 if r.get('alarm') else 0}",
        f"#define MOD_SPEC_DACHA    {1 if r.get('dacha') else 0}",
        "#endif"
    ]
    with open(os.path.join(BUILD_DIR, "Build_Profile.h"), "w", encoding="utf-8") as f:
        f.write("\n".join(hdr) + "\n")

    active_tags = {
        "SENSOR": bool(r.get("sensor")), "LORA": bool(r.get("lora")),
        "ROBOT": bool(r.get("robot")), "CLOCK": bool(r.get("clock")),
        "AI": bool(r.get("ai")), "CAR": bool(r.get("car")),
        "ALARM": bool(r.get("alarm")), "DACHA": bool(r.get("dacha")),
        "ANIM": bool(r.get("clock") and cfg.get("anim_pack", True))
    }
    copied = 0
    for fn in os.listdir(SRC_DIR):
        if not (fn.endswith(".ino") or fn.endswith(".h") or fn.endswith(".cpp")):
            continue
        src_p = os.path.join(SRC_DIR, fn)
        dst_p = os.path.join(BUILD_DIR, fn)
        with open(src_p, "r", encoding="utf-8", errors="ignore") as f:
            txt = f.read()
        if fn == "Config.h" and "Build_Profile.h" not in txt:
            txt = '#include "Build_Profile.h"\n' + txt
        for tag, enabled in active_tags.items():
            if not enabled:
                pat = re.compile(rf"//\s*@MOD_START:{tag}.*?//\s*@MOD_END:{tag}", re.DOTALL)
                txt = pat.sub(f"/* [Модуль {tag} вырезан при сборке] */", txt)
        with open(dst_p, "w", encoding="utf-8") as f:
            f.write(txt)
        copied += 1
    usb_port = cfg.get("usb_port") or "COM4"
    yaml_txt = f"default_fqbn: {b['fqbn']}\ndefault_port: {usb_port}\n"
    with open(os.path.join(BUILD_DIR, "sketch.yaml"), "w", encoding="utf-8") as yf:
        yf.write(yaml_txt)
    if os.path.exists(SRC_DIR):
        with open(os.path.join(SRC_DIR, "sketch.yaml"), "w", encoding="utf-8") as myf:
            myf.write(yaml_txt)
    return {"ok": True, "build_dir": BUILD_DIR, "files": copied, "fqbn": b["fqbn"]}

HTML_UI = r"""<!DOCTYPE html>

<html lang="ru">
<head>
<meta charset="UTF-8">
<title>MeshNTP Station — Конфигуратор сборки</title>
<style>
  body { background: #0f172a; color: #e2e8f0; font-family: system-ui, monospace; margin: 0; padding: 16px; }
  .wrap { max-width: 980px; margin: 0 auto; }
  .hdr { display: flex; justify-content: space-between; align-items: center; background: #1e293b; border: 1px solid #334155; padding: 12px 16px; border-radius: 10px; margin-bottom: 14px; flex-wrap: wrap; gap: 8px; }
  .hdr-title { font-size: 16px; font-weight: bold; color: #38bdf8; }
  .hw-badge { background: #020617; border: 1px solid #0284c7; color: #7dd3fc; padding: 6px 12px; border-radius: 6px; font-size: 12px; }
  .card { background: #1e293b; border: 1px solid #334155; border-radius: 10px; padding: 14px; margin-bottom: 14px; }
  .card h3 { margin: 0 0 10px 0; color: #38bdf8; font-size: 14px; border-bottom: 1px solid #334155; padding-bottom: 6px; }
  .row { display: flex; gap: 10px; flex-wrap: wrap; align-items: center; }
  select, input[type="number"] { background: #0f172a; color: #f8fafc; border: 1px solid #475569; padding: 7px 10px; border-radius: 6px; font-family: inherit; font-size: 13px; }
  button { background: #0284c7; color: #fff; border: none; padding: 8px 14px; border-radius: 6px; cursor: pointer; font-weight: bold; font-family: inherit; }
  button.ok { background: #059669; } button.sec { background: #334155; }
  .grid2 { display: grid; grid-template-columns: repeat(auto-fit, minmax(420px, 1fr)); gap: 12px; }
  .role-box { background: #0f172a; border: 1px solid #334155; border-radius: 8px; padding: 10px 12px; }
  .role-hdr { display: flex; align-items: center; gap: 8px; font-weight: bold; font-size: 14px; cursor: pointer; user-select: none; }
  .chk-mark { display: inline-block; width: 26px; text-align: center; color: #4ade80; font-family: monospace; font-weight: bold; }
  .sub { margin-top: 8px; padding-left: 16px; border-left: 2px solid #334155; font-size: 12px; color: #cbd5e1; display: flex; flex-direction: column; gap: 6px; }
  .bar-bg { background: #020617; border: 1px solid #334155; height: 16px; border-radius: 6px; overflow: hidden; margin-top: 4px; }
  .bar-fill { height: 100%; background: #10b981; transition: width 0.2s, background 0.2s; }
  .res-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; }
  .log-box { background: #020617; border: 1px solid #334155; color: #4ade80; padding: 10px; border-radius: 6px; font-size: 12px; margin-top: 10px; white-space: pre-wrap; }
</style>
</head>
<body>
<div class="wrap">
  <div class="hdr">
    <div class="hdr-title">MeshNTP Station — Прекомпилятор и Конфигуратор</div>
    <div class="hw-badge" id="hw_info">Плата не выбрана</div>
  </div>

  <div class="card">
    <h3>1. Аппаратная платформа (Автодетект USB или выбор из каталога)</h3>
    <div class="row">
      <button type="button" onclick="detectUsb()">Определить плату по USB</button>
      <select id="board_sel" style="flex:1;min-width:280px;" onchange="recalc()"></select>
      <button type="button" class="sec" onclick="toggleChk('web_lite')">
        <span class="chk-mark" id="chk_web_lite">[ ]</span> Web-Lite (экономия RAM)
      </button>
    </div>
    <div id="usb_msg" style="font-size:12px;color:#94a3b8;margin-top:6px;">Нажмите «Определить плату по USB» или выберите модификацию из списка.</div>
  </div>

  <div class="card">
    <h3>2. Комбинируемые роли-галочки [x] (отметьте нужные узлы)</h3>
    <div class="grid2">
      <div class="role-box">
        <div class="role-hdr" onclick="toggleRole('sensor')"><span class="chk-mark" id="r_sensor">[x]</span> 2.1. Сенсор и Промышленные шины</div>
        <div class="sub">
          <div>I2C / 1-Wire / ADC / IP-датчики + встроенные Wi-Fi и BLE (если есть на чипе)</div>
          <div>Шины: UART, MAX232 (RS-232), MAX485 (Modbus), Ethernet RJ-45 (W5500)</div>
          <div style="color:#38bdf8;">* При галке LoRa открывается передача телеметрии в радиоэфир и MQTT</div>
        </div>
      </div>

      <div class="role-box">
        <div class="role-hdr" onclick="toggleRole('lora')"><span class="chk-mark" id="r_lora">[x]</span> 2.2. LoRa и Многоканальный MQTT</div>
        <div class="sub">
          <div class="row">
            <span>Модулей LoRa:</span>
            <select id="lora_cnt" onchange="renderLoraSlots();recalc();">
              <option value="1">1 модуль</option>
              <option value="2">2 модуля (868+433)</option>
              <option value="3">3 модуля</option>
              <option value="4">4 модуля (Матрица)</option>
            </select>
            <span>MQTT брокеров:</span>
            <select id="mqtt_cnt" onchange="recalc()">
              <option value="0">0</option>
              <option value="1" selected>1</option>
              <option value="2">2</option>
              <option value="3">3</option>
              <option value="4">4</option>
              <option value="6">6</option>
            </select>
          </div>
          <div id="lora_slots_box" style="display:flex;flex-direction:column;gap:5px;margin-top:4px;"></div>
        </div>
      </div>

      <div class="role-box">
        <div class="role-hdr" onclick="toggleRole('robot')"><span class="chk-mark" id="r_robot">[ ]</span> 2.3. Робот и Исполнительная автоматика</div>
        <div class="sub">
          <div>Расширители PCA9685 (16-кан. ШИМ) и MCP23017 (16-кан. I/O) — до 32+ реле и LED</div>
          <div>Драйверы двигателей (L298N / TB6612 / BTS7960), шаговые Step/Dir и серво</div>
        </div>
      </div>

      <div class="role-box">
        <div class="role-hdr" onclick="toggleRole('clock')"><span class="chk-mark" id="r_clock">[x]</span> 2.4. Часы и Метеостанция</div>
        <div class="sub">
          <div>Экраны OLED (U8g2) и большие TFT (ST7789 / GC9A01), циферблаты, календарь, погода</div>
          <div class="row">
            <button type="button" class="sec" style="padding:4px 8px;font-size:11px;" onclick="toggleChk('anim_pack')">
              <span class="chk-mark" id="chk_anim_pack">[x]</span> Пакет анимаций переходов
            </button>
          </div>
        </div>
      </div>

      <div class="role-box">
        <div class="role-hdr" onclick="toggleRole('ai')"><span class="chk-mark" id="r_ai">[ ]</span> 2.5. Фейс-модуль ИскИна (Голос и глаза)</div>
        <div class="sub">
          <div>I2S-динамик (MAX98357A) + 4-кан. микшер + I2S-микрофон (INMP441) + голос</div>
          <div>Поворотный механизм камеры-глаз (Pan/Tilt), шлюз ПК, локальный Edge-ИИ и RGB Google-бар</div>
        </div>
      </div>

      <div class="role-box">
        <div class="role-hdr" onclick="toggleRole('all')"><span class="chk-mark" id="r_all">[ ]</span> 2.6. КОМБАЙН («Всё своё всегда с собой»)</div>
        <div class="sub">
          <div>Включает все роли одновременно (оптимально для ESP32-S3 с PSRAM или ESP32-P4)</div>
          <div class="row" style="margin-top:4px;">
            <button type="button" class="sec" style="padding:4px 8px;font-size:11px;" onclick="toggleRole('car')"><span class="chk-mark" id="r_car">[ ]</span> Авто-трекер/БК</button>
            <button type="button" class="sec" style="padding:4px 8px;font-size:11px;" onclick="toggleRole('alarm')"><span class="chk-mark" id="r_alarm">[ ]</span> Сигнализация</button>
            <button type="button" class="sec" style="padding:4px 8px;font-size:11px;" onclick="toggleRole('dacha')"><span class="chk-mark" id="r_dacha">[ ]</span> Дача</button>
          </div>
        </div>
      </div>
    </div>
  </div>

  <div class="card">
    <h3>3. Бюджет памяти и Генерация сборки</h3>
    <div class="res-grid">
      <div>
        <div style="font-size:12px;">Flash (Код + Веб-морда): <b id="fl_txt">0 / 0 КБ (0%)</b></div>
        <div class="bar-bg"><div class="bar-fill" id="fl_bar" style="width:0%"></div></div>
      </div>
      <div>
        <div style="font-size:12px;">Static RAM + Буферы: <b id="rm_txt">0 / 0 КБ (0%)</b></div>
        <div class="bar-bg"><div class="bar-fill" id="rm_bar" style="width:0%"></div></div>
      </div>
    </div>
    <div class="row" style="margin-top:14px;">
      <button type="button" class="ok" onclick="runBuild()">Сгенерировать сборку в build/MeshNTP_Station</button>
    </div>
    <div class="log-box" id="build_log">Готово к сборке...</div>
  </div>
</div>

<script>
let BOARDS = [];
const state = {
  board_id: 's3_v43', web_lite: false, anim_pack: true,
  roles: { sensor: true, lora: true, robot: false, clock: true, ai: false, car: false, alarm: false, dacha: false, all: false }
};

async function initUi() {
  const r = await fetch('/api/boards');
  BOARDS = await r.json();
  const sel = document.getElementById('board_sel');

  const groups = new Object();
  for (let i = 0; i < BOARDS.length; i++) {
    const b = BOARDS[i];
    if (!groups[b.grp]) {
      const og = document.createElement('optgroup'); og.label = b.grp;
      sel.appendChild(og); groups[b.grp] = og;
    }
    const opt = document.createElement('option');
    opt.value = b.id; opt.textContent = b.name;
    groups[b.grp].appendChild(opt);
  }
  sel.value = state.board_id;
  recalc();
}

function toggleChk(key) {
  state[key] = !state[key];
  document.getElementById('chk_' + key).innerText = state[key] ? '[x]' : '[ ]';
  recalc();
}

function toggleRole(k) {
  const allK = new Array('sensor', 'lora', 'robot', 'clock', 'ai', 'car', 'alarm', 'dacha', 'all');
  if (k === 'all') {
    const nv = !state.roles.all;
    for (let i = 0; i < allK.length; i++) state.roles[allK[i]] = nv;
  } else {
    state.roles[k] = !state.roles[k];
    state.roles.all = false;
  }
  for (let i = 0; i < allK.length; i++) {
    const el = document.getElementById('r_' + allK[i]);
    if (el) el.innerText = state.roles[allK[i]] ? '[x]' : '[ ]';
  }
  recalc();
}

function recalc() {
  state.board_id = document.getElementById('board_sel').value;
  let b = BOARDS[0];
  for (let i = 0; i < BOARDS.length; i++) if (BOARDS[i].id === state.board_id) b = BOARDS[i];

  document.getElementById('hw_info').innerText =
    b.arch + ' | ' + b.cores + ' | Flash ' + Math.round(b.flash_kb / 1024 * 10) / 10 + 'MB | RAM ' + b.ram_kb + 'KB' +
    (b.psram_kb > 0 ? (' + PSRAM ' + Math.round(b.psram_kb / 1024) + 'MB') : ' (без PSRAM)') +
    ' | Wi-Fi:' + (b.wifi ? 'Да' : 'Нет') + ' BLE:' + (b.ble ? 'Да' : 'Нет');

  let fl = b.wifi ? 680 : 140;
  let rm = b.wifi ? 68 : 14;
  if (!state.web_lite && b.wifi) { fl += 340; rm += 38; }
  else if (b.wifi) { fl += 90; rm += 12; }

  const r = state.roles;
  if (r.sensor) { fl += 85; rm += 14; }
  if (r.lora) {
    const lc = parseInt(document.getElementById('lora_cnt').value) || 1;
    const mc = parseInt(document.getElementById('mqtt_cnt').value) || 0;
    fl += 110 + lc * 22 + mc * 18;
    rm += 24 + lc * 8 + mc * 6;
  }
  if (r.robot) { fl += 65; rm += 10; }
  if (r.clock) { fl += 190 + (state.anim_pack ? 75 : 0); rm += 28; }
  if (r.ai) { fl += 130; rm += 36; }
  if (r.car) { fl += 70; rm += 12; }
  if (r.alarm) { fl += 45; rm += 8; }
  if (r.dacha) { fl += 45; rm += 8; }

  const appFlashMax = Math.max(32, Math.min(3145, Math.round(b.flash_kb * 0.45)));
  const effRamMax = b.ram_kb + Math.round(b.psram_kb * 0.35);
  const flPct = Math.min(100, Math.round((fl / appFlashMax) * 100));
  const rmPct = Math.min(100, Math.round((rm / effRamMax) * 100));

  document.getElementById('fl_txt').innerText = fl + ' / ' + appFlashMax + ' КБ (' + flPct + '%)';
  document.getElementById('rm_txt').innerText = rm + ' / ' + effRamMax + ' КБ (' + rmPct + '%)';
  const fb = document.getElementById('fl_bar'), rb = document.getElementById('rm_bar');
  fb.style.width = flPct + '%'; fb.style.background = flPct > 90 ? '#ef4444' : (flPct > 75 ? '#f59e0b' : '#10b981');
  rb.style.width = rmPct + '%'; rb.style.background = rmPct > 90 ? '#ef4444' : (rmPct > 75 ? '#f59e0b' : '#10b981');
}

async function detectUsb() {
  document.getElementById('usb_msg').innerText = 'Сканирование USB / COM портов...';
  const r = await fetch('/api/detect');
  const d = await r.json();
  document.getElementById('usb_msg').innerText = d.details;
  if (d.found && d.board_id) {
    document.getElementById('board_sel').value = d.board_id;
    recalc();
  }
}

function renderLoraSlots() {
  const cnt = parseInt(document.getElementById('lora_cnt').value) || 1;
  const box = document.getElementById('lora_slots_box');
  const savedP = new Object(), savedR = new Object();
  for (let i = 1; i <= 4; i++) {
    const ep = document.getElementById('lora_proto_' + i);
    const er = document.getElementById('lora_profile_' + i);
    if (ep) savedP[i] = ep.value;
    if (er) savedR[i] = er.value;
  }
  const defP = new Array('', 'meshtastic', 'kiss', 'raw_sens', 'reticulum');
  let html = '';
  for (let i = 1; i <= cnt; i++) {
    const pv = savedP[i] || defP[i];
    const rv = savedR[i] || 'client';
    html += '<div class="row" style="background:#1e293b;padding:4px 6px;border-radius:4px;">' +
      '<b style="color:#38bdf8;min-width:54px;">LoRa #' + i + ':</b>' +
      '<select id="lora_proto_' + i + '" onchange="recalc()">' +
        '<option value="meshtastic"' + (pv==='meshtastic'?' selected':'') + '>Meshtastic</option>' +
        '<option value="kiss"' + (pv==='kiss'?' selected':'') + '>KISS (APRS/AX.25)</option>' +
        '<option value="raw_sens"' + (pv==='raw_sens'?' selected':'') + '>Своя сеть датчиков</option>' +
        '<option value="reticulum"' + (pv==='reticulum'?' selected':'') + '>Reticulum</option>' +
      '</select>' +
      '<select id="lora_profile_' + i + '" onchange="recalc()">' +
        '<option value="client"' + (rv==='client'?' selected':'') + '>Client</option>' +
        '<option value="router"' + (rv==='router'?' selected':'') + '>Router</option>' +
        '<option value="repeater"' + (rv==='repeater'?' selected':'') + '>Repeater</option>' +
        '<option value="tracker"' + (rv==='tracker'?' selected':'') + '>Tracker</option>' +
      '</select></div>';
  }
  box.innerHTML = html;
}

async function runBuild() {
  const payload = Object.assign({}, state, {
    lora_cnt: document.getElementById('lora_cnt').value,
    mqtt_cnt: document.getElementById('mqtt_cnt').value
  });
  for (let i = 1; i <= 4; i++) {
    const ep = document.getElementById('lora_proto_' + i);
    const er = document.getElementById('lora_profile_' + i);
    if (ep) payload['lora_proto_' + i] = ep.value;
    if (er) payload['lora_profile_' + i] = er.value;
  }
  const r = await fetch('/api/build', { method: 'POST', headers: {'Content-Type': 'application/json'}, body: JSON.stringify(payload) });
  const d = await r.json();
  document.getElementById('build_log').innerText =
    'Сборка успешно завершена!\nПапка скетча: ' + d.build_dir + '\nОбработано файлов: ' + d.files + '\nПлата Arduino FQBN: ' + d.fqbn;
}

renderLoraSlots();
initUi();
</script>

</body>
</html>"""

class BuilderHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/api/boards":
            res = json.dumps(BOARDS_DB, ensure_ascii=False).encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.end_headers()
            self.wfile.write(res)
        elif self.path == "/api/detect":
            res = json.dumps(detect_usb_hardware(), ensure_ascii=False).encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.end_headers()
            self.wfile.write(res)
        else:
            page = HTML_UI.encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.end_headers()
            self.wfile.write(page)



    def do_POST(self):
        if self.path == "/api/build":
            ln = int(self.headers.get("Content-Length", 0))
            data = json.loads(self.rfile.read(ln).decode("utf-8"))
            res = json.dumps(generate_build(data), ensure_ascii=False).encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.end_headers()
            self.wfile.write(res)

    def log_message(self, fmt, *args):
        pass

if __name__ == "__main__":
    port = 8765
    srv = HTTPServer(("127.0.0.1", port), BuilderHandler)
    print(f"MeshNTP Builder запущен: http://127.0.0.1:{port}")
    webbrowser.open(f"http://127.0.0.1:{port}")
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        print("\nКонфигуратор остановлен.")
