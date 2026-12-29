#!/usr/bin/env python3
# -*- coding: utf-8 -*-
import os, re, sys, glob, json, shutil, subprocess, webbrowser
from datetime import datetime
from http.server import HTTPServer, BaseHTTPRequestHandler

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
SKETCH_DIR = BASE_DIR if any(fn.endswith(".ino") for fn in os.listdir(BASE_DIR)) else os.path.join(BASE_DIR, "MeshNTP_Station")
SKETCH_YAML = os.path.join(SKETCH_DIR, "sketch.yaml")
VAULT_DIR = os.path.join(BASE_DIR, "yaml_vault")

BOARD_MODELS = [
    {"id": "auto", "label": "Автоопределение по железу"},
    {"id": "LoRa32V4.3", "label": "Heltec LoRa 32 V4.3 (ESP32-S3, 16MB + 2MB PSRAM)"},
    {"id": "LoRa32V4.2", "label": "Heltec LoRa 32 V4.2 (ESP32-S3, 16MB + 2MB PSRAM)"},
    {"id": "LoRa32V3", "label": "Heltec LoRa 32 V3 (ESP32-S3, 8MB, без PSRAM)"},
    {"id": "ESP32-S3-N16R8", "label": "ESP32-S3 N16R8 (16MB + 8MB OPI PSRAM)"},
    {"id": "ESP32-S3-Std", "label": "ESP32-S3 Dev Module"},
    {"id": "ESP32-C3-Mini", "label": "ESP32-C3 SuperMini (4MB)"},
    {"id": "ESP32-C6-Dev", "label": "ESP32-C6 DevKit (8MB)"},
    {"id": "ESP32-DevKit", "label": "ESP32 Classic WROOM (4MB)"},
    {"id": "nRF52840", "label": "nRF52840 ProMicro / Nice!Nano / RAK4631"},
    {"id": "STM32F103", "label": "STM32F103C8T6 Blue Pill"},
    {"id": "STM32F411", "label": "STM32F411CEU6 Black Pill"},
    {"id": "RP2040-PicoW", "label": "Raspberry Pi Pico / Pico W (RP2040)"},
    {"id": "RP2350-Pico2", "label": "Raspberry Pi Pico 2 / Pico 2W (RP2350)"},
    {"id": "ATmega328P-Nano", "label": "Arduino Nano / UNO R3 (ATmega328P)"},
    {"id": "ATmega2560-Mega", "label": "Arduino Mega 2560 (ATmega2560)"}
]

def read_usb_registry_nonblocking():
    devs = []
    if os.name == "nt":
        try:
            ps_cmd = "[Console]::OutputEncoding=[System.Text.Encoding]::UTF8; Get-PnpDevice -Class Ports -Status OK | Select-Object FriendlyName,InstanceId | ConvertTo-Json"
            ps = subprocess.run(["powershell", "-NoProfile", "-Command", ps_cmd], capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=4)
            if ps.stdout and ps.stdout.strip():
                items = json.loads(ps.stdout)
                if isinstance(items, dict):
                    items = [items]
                for it in items:
                    fn = str(it.get("FriendlyName", ""))
                    iid = str(it.get("InstanceId", ""))
                    mc = re.search(r"\((COM\d+)\)", fn)
                    mv = re.search(r"VID_([0-9A-Fa-f]{4})", iid)
                    mp = re.search(r"PID_([0-9A-Fa-f]{4})", iid)
                    ser = iid.split("\\")[-1] if "\\" in iid else ""
                    if mc:
                        devs.append({"port": mc.group(1), "desc": fn, "vid": int(mv.group(1), 16) if mv else 0, "pid": int(mp.group(1), 16) if mp else 0, "serial": ser})
        except Exception:
            pass
    if not devs:
        try:
            import serial.tools.list_ports
            for sp in serial.tools.list_ports.comports():
                devs.append({"port": sp.device, "desc": sp.description or "", "vid": sp.vid or 0, "pid": sp.pid or 0, "serial": sp.serial_number or ""})
        except Exception:
            pass
    return devs

def read_ide_last_build():
    patterns = [os.path.join(os.environ.get("TEMP", ""), "arduino", "sketches", "*", "build.options.json"), os.path.join(os.path.expanduser("~"), "AppData", "Local", "Temp", "arduino", "sketches", "*", "build.options.json")]
    files = []
    for pat in patterns:
        files.extend(glob.glob(pat))
    best_f, best_t = "", 0
    for fp in files:
        try:
            with open(fp, "r", encoding="utf-8", errors="ignore") as f:
                txt = f.read()
            if "MeshNTP_Station" in txt or any(fn.replace(".ino", "") in txt for fn in os.listdir(SKETCH_DIR) if fn.endswith(".ino")):
                mt = os.path.getmtime(fp)
                if mt > best_t:
                    best_t, best_f = mt, fp
        except Exception:
            pass
    if not best_f:
        return {"found": False}
    try:
        with open(best_f, "r", encoding="utf-8", errors="ignore") as f:
            d = json.load(f)
        return {"found": True, "fqbn": d.get("fqbn", ""), "port": d.get("port", ""), "time": datetime.fromtimestamp(best_t).strftime("%Y-%m-%d %H:%M:%S")}
    except Exception:
        return {"found": False}
def probe_esp_hardware(forced_port=""):
    reg_devs = read_usb_registry_nonblocking()
    ports = [forced_port] if forced_port else [d["port"] for d in reg_devs]
    if not ports and os.name == "nt":
        ports = [f"COM{i}" for i in range(1, 20)]

    for p in ports:
        if not p:
            continue
        rdev = next((d for d in reg_devs if d["port"] == p), {"port": p, "desc": "", "vid": 0, "pid": 0, "serial": ""})
        ser_hex = re.sub(r"[^0-9a-fA-F]", "", rdev["serial"]).lower()
        for cmd in [[sys.executable, "-m", "esptool"], ["esptool.py"], ["esptool"]]:
            try:
                res = subprocess.run(cmd + ["--port", p, "flash-id"], capture_output=True, text=True, timeout=6)
                out = (res.stdout or "") + "\n" + (res.stderr or "")
                if "Detecting chip type..." not in out:
                    continue
                m_chip = re.search(r"Chip type:\s*([^\r\n]+)", out) or re.search(r"Chip is ([^\r\n]+)", out)
                raw_chip = m_chip.group(1).strip() if m_chip else "ESP32"
                cf = "ESP32-S3" if "ESP32-S3" in raw_chip else ("ESP32-C3" if "ESP32-C3" in raw_chip else ("ESP32-C6" if "ESP32-C6" in raw_chip else ("ESP32-H2" if "ESP32-H2" in raw_chip else ("ESP32-S2" if "ESP32-S2" in raw_chip else "ESP32"))))
                m_mac = re.search(r"MAC:\s*([0-9a-fA-F:]{17})", out)
                mac = m_mac.group(1).lower() if m_mac else (":".join(ser_hex[i:i+2] for i in range(0, 12, 2)) if len(ser_hex) >= 12 else "00:00:00:00:00:00")
                mac_clean = mac.replace(":", "")
                pts = mac.split(":")
                nid = "".join(pts[2:6]) if len(pts) == 6 else mac_clean[-8:]
                sn = "".join(pts[4:6]) if len(pts) == 6 else mac_clean[-4:]
                m_fl = re.search(r"Detected flash size:\s*(\d+)MB", out)
                fl = int(m_fl.group(1)) if m_fl else (16 if cf == "ESP32-S3" else 4)
                m_ps = re.search(r"PSRAM\s*(\d+)MB", out)
                ps = int(m_ps.group(1)) if m_ps else (2 if "PSRAM" in out else 0)
                opi = ("OPI" in out.upper())
                hint = "LoRa32V4.3" if (cf == "ESP32-S3" and fl == 16 and ps == 2) else ("LoRa32V3" if (cf == "ESP32-S3" and fl == 8 and ps == 0) else ("ESP32-S3-N16R8" if (cf == "ESP32-S3" and fl == 16 and ps >= 8) else ""))
                return {"ok": True, "port": p, "raw_chip": raw_chip, "chip_family": cf, "board_hint": hint, "mac": mac, "mac_clean": mac_clean, "usb_serial": rdev["serial"], "node_id": nid, "short_name": sn, "flash_mb": fl, "psram_mb": ps, "psram_opi": opi, "usb_mode": "Direct esptool"}
            except Exception:
                continue

        vid, pid, dl = rdev["vid"], rdev["pid"], rdev["desc"].lower()
        cf, hint, fl, ps = "", "", 0, 0
        if vid == 0x303A:
            cf, hint, fl, ps = ("ESP32-C3", "ESP32-C3-Mini", 4, 0) if pid in (0x1001, 0x0002) and "c3" in dl else ("ESP32-S3", "LoRa32V4.3", 16, 2)
        elif vid in (0x239A, 0x1915) or "nrf" in dl or "rak4631" in dl:
            cf, hint, fl, ps = "nRF52", "nRF52840", 1, 0
        elif vid == 0x0483 or "stm32" in dl:
            cf, hint, fl, ps = "STM32", ("STM32F411" if "f4" in dl else "STM32F103"), 1, 0
        elif vid == 0x2E8A or "pico" in dl or "rp2040" in dl or "rp2350" in dl:
            is2 = ("2350" in dl or pid in (0x000F, 0x0010))
            cf, hint, fl, ps = ("RP2350" if is2 else "RP2040"), ("RP2350-Pico2" if is2 else "RP2040-PicoW"), (4 if is2 else 2), 0
        elif vid == 0x2341 or "arduino" in dl or "ch340" in dl:
            cf, hint, fl, ps = ("ATmega2560", "ATmega2560-Mega", 0, 0) if "2560" in dl else ("ATmega328P", "ATmega328P-Nano", 0, 0)
        if cf:
            sc = (ser_hex if len(ser_hex) >= 12 else ser_hex.ljust(12, "0"))[:12]
            mac, nid, sn = ":".join(sc[i:i+2] for i in range(0, 12, 2)), sc[-8:], sc[-4:]
            v_hit = next((v for v in scan_vault() if (rdev["serial"] and v.get("meta", {}).get("usb_serial") == rdev["serial"]) or sc in v["file"]), None)
            if v_hit and v_hit.get("meta"):
                mt = v_hit["meta"]
                fl, ps, hint = mt.get("flash_mb", fl), mt.get("psram_mb", ps), mt.get("model", hint)
                if mt.get("mac"):
                    mac, sc = mt["mac"], mt["mac"].replace(":", "")
                    nid, sn = mt.get("node_id", sc[-8:]), mt.get("short_name", sc[-4:])
            return {"ok": True, "port": p, "raw_chip": f"{cf} ({rdev['desc']})", "chip_family": cf, "board_hint": hint, "mac": mac, "mac_clean": sc, "usb_serial": rdev["serial"], "node_id": nid, "short_name": sn, "flash_mb": fl, "psram_mb": ps, "psram_opi": False, "usb_mode": "USB Registry (Port busy by IDE)"}
    return {"ok": False, "error": "Плата не обнаружена. Подключите USB и нажмите «Опросить»."}
def build_fqbn_from_hw(hw, override_model="auto"):
    m = override_model if (override_model and override_model != "auto") else hw.get("board_hint", "")
    cf, fl, ps, opi = hw.get("chip_family", "ESP32-S3"), int(hw.get("flash_mb", 16)), int(hw.get("psram_mb", 2)), bool(hw.get("psram_opi", False))
    if m == "nRF52840" or cf == "nRF52": return "adafruit:nrf52:feather52840"
    if m == "STM32F103": return "STMicroelectronics:stm32:GenF1:pnum=BLUEPILL_F103C8"
    if m == "STM32F411" or cf == "STM32": return "STMicroelectronics:stm32:GenF4:pnum=BLACKPILL_F411CE"
    if m == "RP2350-Pico2" or cf == "RP2350": return "rp2040:rp2040:rpipico2w"
    if m == "RP2040-PicoW" or cf == "RP2040": return "rp2040:rp2040:rpipicow"
    if m == "ATmega2560-Mega" or cf == "ATmega2560": return "arduino:avr:mega"
    if m == "ATmega328P-Nano" or cf == "ATmega328P": return "arduino:avr:nano"
    if m == "LoRa32V3": fl, ps, opi = 8, 0, False
    elif m in ("LoRa32V4.3", "LoRa32V4.2"): fl, ps, opi = 16, 2, False
    elif m == "ESP32-S3-N16R8": fl, ps, opi = 16, 8, True
    if cf == "ESP32-S3":
        fl_s, part_s = ("16M", "app3M_fat9_16MB") if fl >= 16 else (("8M", "default_8MB") if fl >= 8 else ("4M", "default"))
        ps_s = "opi" if (ps > 0 and opi) else ("enabled" if ps > 0 else "disabled")
        return f"esp32:esp32:esp32s3:FlashSize={fl_s},PartitionScheme={part_s},PSRAM={ps_s},USBMode=hwcdc,CDCOnBoot=cdc,FlashMode=qio,UploadSpeed=921600"
    if cf == "ESP32-C3": return "esp32:esp32:esp32c3:FlashSize=4M,PartitionScheme=default,CDCOnBoot=cdc,UploadSpeed=921600"
    if cf == "ESP32-C6": return "esp32:esp32:esp32c6:FlashSize=8M,PartitionScheme=default_8MB,CDCOnBoot=cdc,UploadSpeed=921600"
    return "esp32:esp32:esp32:FlashSize=4M,PartitionScheme=default,UploadSpeed=921600"

def parse_yaml_file(path):
    if not os.path.exists(path): return {"exists": False, "path": path, "fqbn": "", "port": "", "meta": {}, "raw": ""}
    with open(path, "r", encoding="utf-8", errors="ignore") as f: raw = f.read()
    fqbn, port, meta = "", "", {}
    for line in raw.splitlines():
        s = line.strip()
        if s.startswith("default_fqbn:"): fqbn = s.split(":", 1)[1].strip()
        elif s.startswith("default_port:"): port = s.split(":", 1)[1].strip()
        elif s.startswith("# @META:"):
            try: meta = json.loads(s.split(":", 1)[1].strip())
            except Exception: pass
    return {"exists": True, "path": path, "fqbn": fqbn, "port": port, "meta": meta, "raw": raw}

def make_vault_filename(hw, model_name=""):
    cf = hw.get("chip_family", "ESP32")
    hint = model_name if (model_name and model_name != "auto") else hw.get("board_hint", "")
    prefix = re.sub(r"[^a-zA-Z0-9._()-]", "_", f"{cf}({hint})" if hint else cf)
    return f"{prefix}-{hw.get('node_id', '00000000')}-{hw.get('mac_clean', '000000000000')}.yaml"

def scan_vault(hw=None):
    os.makedirs(VAULT_DIR, exist_ok=True)
    items, nid, mac = [], (hw.get("node_id", "") if hw else ""), (hw.get("mac_clean", "") if hw else "")
    for fn in sorted(os.listdir(VAULT_DIR)):
        if not fn.endswith(".yaml"): continue
        p = parse_yaml_file(os.path.join(VAULT_DIR, fn))
        items.append({"file": fn, "fqbn": p["fqbn"], "port": p["port"], "meta": p["meta"], "exact_match": bool((mac and mac in fn) or (nid and nid in fn))})
    return items

def check_yaml_match(hw, cur_yaml):
    if not cur_yaml.get("exists") or not cur_yaml.get("fqbn"): return {"match": False, "reasons": ["sketch.yaml отсутствует"]}
    if not hw or not hw.get("ok"): return {"match": False, "reasons": ["Плата не опрошена"]}
    reasons, fq = [], cur_yaml["fqbn"]
    if hw["chip_family"].lower().replace("-", "") not in fq.lower(): reasons.append(f"Несовпадение чипа: плата {hw['chip_family']}")
    if "FlashSize=" in fq and f"FlashSize={hw['flash_mb']}M" not in fq: reasons.append(f"Несовпадение Flash: на плате {hw['flash_mb']}MB")
    if hw["chip_family"] == "ESP32-S3":
        if hw["psram_mb"] > 0 and "PSRAM=disabled" in fq: reasons.append("На плате есть PSRAM, но в YAML отключена")
        if hw["psram_mb"] == 0 and ("PSRAM=enabled" in fq or "PSRAM=opi" in fq): reasons.append("На плате НЕТ PSRAM, но в YAML она включена")
    if cur_yaml["port"] and hw["port"] and cur_yaml["port"] != hw["port"]: reasons.append(f"COM-порт отличается: плата {hw['port']}, YAML {cur_yaml['port']}")
    mm = cur_yaml.get("meta", {}).get("mac", "")
    if mm and hw["mac"] and mm != hw["mac"]: reasons.append(f"YAML от другой платы ({mm} != {hw['mac']})")
    return {"match": len(reasons) == 0, "reasons": reasons}

def write_sketch_yaml(hw, fqbn, port, model_name="", backup_old=True):
    os.makedirs(SKETCH_DIR, exist_ok=True); os.makedirs(VAULT_DIR, exist_ok=True)
    cur = parse_yaml_file(SKETCH_YAML)
    if backup_old and cur["exists"] and cur["fqbn"]:
        om = cur.get("meta", {})
        b_name = make_vault_filename({"chip_family": om.get("chip_family", "ESP32"), "board_hint": om.get("model", ""), "node_id": om.get("node_id", "unk"), "mac_clean": om.get("mac", "").replace(":", "")}) if om.get("mac") else ("BACKUP-" + datetime.now().strftime("%Y%m%d_%H%M%S") + ".yaml")
        shutil.copy2(SKETCH_YAML, os.path.join(VAULT_DIR, b_name))
    hint = model_name if (model_name and model_name != "auto") else hw.get("board_hint", "")
    meta = {"chip_family": hw.get("chip_family", "ESP32"), "model": hint, "node_id": hw.get("node_id", ""), "short_name": hw.get("short_name", ""), "mac": hw.get("mac", ""), "usb_serial": hw.get("usb_serial", ""), "flash_mb": hw.get("flash_mb", 0), "psram_mb": hw.get("psram_mb", 0), "updated": datetime.now().strftime("%Y-%m-%d %H:%M:%S")}
    content = "# Auto sketch.yaml\n# @META:" + json.dumps(meta, ensure_ascii=False) + "\ndefault_fqbn: " + fqbn + "\ndefault_port: " + port + "\n"
    with open(SKETCH_YAML, "w", encoding="utf-8") as f: f.write(content)
    v_name = make_vault_filename(hw, model_name)
    with open(os.path.join(VAULT_DIR, v_name), "w", encoding="utf-8") as vf: vf.write(content)
    return {"ok": True, "vault_file": v_name}
def build_html_page():
    lines = [
        "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><title>Board & YAML Sync</title>",
        "<style>body{background:#0f172a;color:#e2e8f0;font-family:system-ui,monospace;margin:0;padding:16px}",
        ".wrap{max-width:1040px;margin:0 auto}.hdr{display:flex;justify-content:space-between;align-items:center;background:#1e293b;border:1px solid #334155;padding:12px 16px;border-radius:10px;margin-bottom:12px;flex-wrap:wrap;gap:8px}",
        ".grid2{display:grid;grid-template-columns:repeat(auto-fit,minmax(450px,1fr));gap:12px;margin-bottom:12px}",
        ".card{background:#1e293b;border:1px solid #334155;border-radius:10px;padding:14px}.card h3{margin:0 0 10px 0;color:#38bdf8;font-size:14px;border-bottom:1px solid #334155;padding-bottom:6px}",
        ".kv{display:grid;grid-template-columns:150px 1fr;gap:6px;font-size:12.5px;margin-bottom:5px}.kv span{color:#94a3b8}",
        ".row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}select,input{background:#0f172a;color:#f8fafc;border:1px solid #475569;padding:7px 9px;border-radius:6px;font-size:12px}",
        "button{background:#0284c7;color:#fff;border:none;padding:8px 12px;border-radius:6px;cursor:pointer;font-weight:bold;font-size:12px}button.ok{background:#059669}button.warn{background:#d97706}button.sec{background:#334155}",
        ".banner{padding:10px 14px;border-radius:8px;margin-bottom:12px;font-size:13px;border:1px solid}.b-ok{background:rgba(16,185,129,0.12);border-color:#10b981;color:#6ee7b7}.b-err{background:rgba(239,68,68,0.14);border-color:#ef4444;color:#fca5a5}",
        "table{width:100%;border-collapse:collapse;font-size:12px;margin-top:8px}th,td{border-bottom:1px solid #334155;padding:7px 8px;text-align:left}th{color:#38bdf8;background:#0f172a}",
        ".tag-m{background:#059669;color:#fff;padding:2px 6px;border-radius:4px;font-size:11px}pre{background:#020617;border:1px solid #334155;padding:8px;border-radius:6px;font-size:11px;overflow-x:auto;color:#7dd3fc}</style></head><body>",
        "<div class='wrap'><div class='hdr'><b style='color:#38bdf8;font-size:15px;'>ESP / MCU &amp; Arduino IDE Sync Manager</b>",
        "<div class='row'><button type='button' class='sec' id='lang_btn' onclick='toggleLang()'>RU / EN</button><select id='port_sel'><option value=''>Auto COM</option></select><button type='button' id='btn_probe' onclick='refreshAll()'>Опросить плату (без блокировки IDE)</button></div></div>",
        "<div id='cmp_banner' class='banner b-err'>Нажмите «Опросить плату»...</div>",
        "<div class='grid2'><div class='card'><h3>1. Подключённая плата (USB / Реестр)</h3><div id='hw_box'>Ожидание...</div>",
        "<div class='row' style='margin-top:8px;'><span>Модель:</span><select id='model_sel' style='flex:1;' onchange='genFqbnFromModel()'></select></div></div>",
        "<div class='card'><h3>2. Редактор sketch.yaml и Синхронизация с Arduino IDE</h3><div id='ide_box' style='font-size:12px;color:#fbbf24;margin-bottom:8px;'></div>",
        "<div style='font-size:11.5px;color:#94a3b8;margin-bottom:3px;'>Строка параметров FQBN (можно править вручную):</div>",
        "<input type='text' id='fqbn_inp' style='width:100%;box-sizing:border-box;margin-bottom:8px;font-family:monospace;'>",
        "<div class='row'><button type='button' class='ok' onclick='applyNewYaml()'>Записать в sketch.yaml + Резерв</button>",
        "<button type='button' class='warn' onclick='pullFromIde()'>Забрать удачную сборку из Arduino IDE</button></div><pre id='yaml_raw' style='margin-top:8px;'></pre></div></div>",
        "<div class='card'><h3>3. Единый резерв профилей по ID / MAC (yaml_vault/)</h3><table><thead><tr><th>Файл профиля</th><th>Порт</th><th>FQBN</th><th>Действие</th></tr></thead><tbody id='vault_tbl'></tbody></table></div></div>",
        "<script>let lastSt=null;",
        "async function init(){const r=await fetch('/api/status');const d=await r.json();document.getElementById('model_sel').innerHTML=(d.models||[]).map(m=>'<option value=\"'+m.id+'\">'+m.label+'</option>').join('');document.getElementById('port_sel').innerHTML='<option value=\"\">Автопоиск COM</option>'+(d.ports||[]).map(p=>'<option value=\"'+p+'\">'+p+'</option>').join('');renderSt(d);}",
        "async function refreshAll(){const p=document.getElementById('port_sel').value;const r=await fetch('/api/probe?port='+encodeURIComponent(p));renderSt(await r.json());}",
        "async function genFqbnFromModel(){if(!lastSt||!lastSt.hw||!lastSt.hw.ok)return;const m=document.getElementById('model_sel').value;const r=await fetch('/api/fqbn',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({hw:lastSt.hw,model:m})});const d=await r.json();if(d.fqbn)document.getElementById('fqbn_inp').value=d.fqbn;}",
        "function pullFromIde(){if(lastSt&&lastSt.ide&&lastSt.ide.found){document.getElementById('fqbn_inp').value=lastSt.ide.fqbn;if(lastSt.ide.port)document.getElementById('port_sel').value=lastSt.ide.port;alert('Параметры последней сборки из Arduino IDE подставлены в поле FQBN! Нажмите «Записать в sketch.yaml + Резерв».');}else{alert('Кэш сборки Arduino IDE не найден.');}}",
        "function renderSt(d){lastSt=d;const hw=d.hw||{},ym=d.yaml||{},cmp=d.compare||{match:false,reasons:[]},ide=d.ide||{};const bn=document.getElementById('cmp_banner');",
        "if(cmp.match){bn.className='banner b-ok';bn.innerHTML='<b>СОВПАДЕНИЕ 100%:</b> sketch.yaml соответствует плате <b>'+hw.chip_family+' ('+(hw.board_hint||hw.short_name)+')</b>';}else{bn.className='banner b-err';bn.innerHTML='<b>НЕСООТВЕТСТВИЕ:</b><ul style=\"margin:4px 0 0 18px;\">'+(cmp.reasons||[]).map(x=>'<li>'+x+'</li>').join('')+'</ul>';}",
        "const ib=document.getElementById('ide_box');ib.innerHTML=ide.found?('Последняя компиляция в IDE ('+ide.time+'): <code>'+ide.fqbn.substring(0,58)+'...</code>'):'Кэш компиляции Arduino IDE пуст';",
        "const hb=document.getElementById('hw_box');if(!hw.ok){hb.innerHTML='<div style=\"color:#fca5a5;\">'+(hw.error||'Плата не найдена')+'</div>';}else{if(hw.board_hint)document.getElementById('model_sel').value=hw.board_hint;hb.innerHTML='<div class=\"kv\"><span>Порт / Режим:</span><b>'+hw.port+' ('+hw.usb_mode+')</b></div><div class=\"kv\"><span>Чип:</span><b>'+hw.raw_chip+'</b></div><div class=\"kv\"><span>Плата:</span><b style=\"color:#4ade80;\">'+(hw.board_hint||hw.chip_family)+'</b></div><div class=\"kv\"><span>Память:</span><b>'+hw.flash_mb+'MB Flash / '+hw.psram_mb+'MB PSRAM</b></div><div class=\"kv\"><span>Узел ID / MAC:</span><b>!'+hw.node_id+' / '+hw.mac+'</b></div>';if(!document.getElementById('fqbn_inp').value)document.getElementById('fqbn_inp').value=d.suggested_fqbn||ym.fqbn||'';}",
        "if(ym.fqbn&&!document.getElementById('fqbn_inp').value)document.getElementById('fqbn_inp').value=ym.fqbn;document.getElementById('yaml_raw').innerText=ym.exists?ym.raw:'Файл sketch.yaml ещё не создан.';",
        "const vt=document.getElementById('vault_tbl');const vl=d.vault||[];vt.innerHTML=vl.length?vl.map(v=>'<tr><td><b>'+v.file+'</b>'+(v.exact_match?' <span class=\"tag-m\">ЭТА ПЛАТА</span>':'')+'</td><td>'+(v.port||'-')+'</td><td style=\"font-size:11px;\">'+v.fqbn+'</td><td><button type=\"button\" class=\"sec\" onclick=\"restoreV(\\''+v.file+'\\')\">Подсунуть IDE</button></td></tr>').join(''):'<tr><td colspan=\"4\">Резерв пуст</td></tr>';}",
        "async function applyNewYaml(){const fq=document.getElementById('fqbn_inp').value.trim();if(!fq){alert('Поле FQBN пусто!');return;}const hw=(lastSt&&lastSt.hw&&lastSt.hw.ok)?lastSt.hw:{chip_family:'ESP32',node_id:'manual',mac:'00:00:00:00:00:00',mac_clean:'000000000000',port:document.getElementById('port_sel').value||'COM4'};const m=document.getElementById('model_sel').value;const r=await fetch('/api/apply',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({hw:hw,model:m,fqbn:fq,port:document.getElementById('port_sel').value||hw.port})});if((await r.json()).ok){alert('Записано в sketch.yaml и сохранено в резерв!');refreshAll();}}",
        "let curLang=localStorage.getItem('ym_lang')||'ru';",
        "function toggleLang(){curLang=(curLang==='ru')?'en':'ru';localStorage.setItem('ym_lang',curLang);applyLang();}",
        "function applyLang(){const en=curLang==='en';document.getElementById('lang_btn').innerText=en?'EN / RU':'RU / EN';document.getElementById('btn_probe').innerText=en?'Probe Board (IDE Safe)':'Опросить плату (без блокировки IDE)';const h3=document.querySelectorAll('.card h3');if(h3.length>=3){h3[0].innerText=en?'1. Connected Board (USB / Registry)':'1. Подключённая плата (USB / Реестр)';h3[1].innerText=en?'2. sketch.yaml Editor & Arduino IDE Sync':'2. Редактор sketch.yaml и Синхронизация с Arduino IDE';h3[2].innerText=en?'3. Unified Profile Vault by ID / MAC (yaml_vault/)':'3. Единый резерв профилей по ID / MAC (yaml_vault/)';}}",
        "async function restoreV(f){const p=(lastSt&&lastSt.hw&&lastSt.hw.ok)?lastSt.hw.port:document.getElementById('port_sel').value;const r=await fetch('/api/restore',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({file:f,port:p})});if((await r.json()).ok){alert(curLang==='en'?'Profile restored to sketch.yaml!':'Профиль подставлен в sketch.yaml для Arduino IDE!');refreshAll();}}",
        "applyLang();init();</script></body></html>"
    ]
    return "\n".join(lines)

class YamlMgrHandler(BaseHTTPRequestHandler):
    def send_json(self, obj):
        self.send_response(200); self.send_header("Content-Type", "application/json; charset=utf-8"); self.end_headers()
        self.wfile.write(json.dumps(obj, ensure_ascii=False).encode("utf-8"))

    def do_GET(self):
        if self.path.startswith("/api/status") or self.path.startswith("/api/probe"):
            qp = self.path.split("port=", 1)[1].split("&")[0] if "port=" in self.path else ""
            hw = probe_esp_hardware(qp) if self.path.startswith("/api/probe") else {"ok": False, "error": "Нажмите «Опросить плату»"}
            cy = parse_yaml_file(SKETCH_YAML)
            sug = build_fqbn_from_hw(hw) if hw.get("ok") else ""
            self.send_json({"ports": [d["port"] for d in read_usb_registry_nonblocking()], "models": BOARD_MODELS, "hw": hw, "yaml": cy, "compare": check_yaml_match(hw, cy), "vault": scan_vault(hw if hw.get("ok") else None), "ide": read_ide_last_build(), "suggested_fqbn": sug})
        else:
            self.send_response(200); self.send_header("Content-Type", "text/html; charset=utf-8"); self.end_headers()
            self.wfile.write(build_html_page().encode("utf-8"))

    def do_POST(self):
        ln = int(self.headers.get("Content-Length", 0))
        b = json.loads(self.rfile.read(ln).decode("utf-8")) if ln > 0 else {}
        if self.path == "/api/fqbn":
            self.send_json({"fqbn": build_fqbn_from_hw(b.get("hw", {}), b.get("model", "auto"))})
        elif self.path == "/api/apply":
            hw = b.get("hw", {})
            self.send_json(write_sketch_yaml(hw, b.get("fqbn", ""), b.get("port") or hw.get("port", "COM4"), b.get("model", "auto"), True))
        elif self.path == "/api/restore":
            src = os.path.join(VAULT_DIR, os.path.basename(b.get("file", "")))
            if os.path.exists(src):
                os.makedirs(SKETCH_DIR, exist_ok=True)
                shutil.copy2(src, SKETCH_YAML)
                if b.get("port"):
                    with open(SKETCH_YAML, "r", encoding="utf-8") as f:
                        txt = re.sub(r"default_port:\s*\S+", f"default_port: {b['port']}", f.read())
                    with open(SKETCH_YAML, "w", encoding="utf-8") as f:
                        f.write(txt)
                self.send_json({"ok": True})
            else:
                self.send_json({"ok": False})

    def log_message(self, fmt, *args):
        pass

if __name__ == "__main__":
    srv = HTTPServer(("127.0.0.1", 8766), YamlMgrHandler)
    print("ESP & IDE Sync Manager: http://127.0.0.1:8766")
    webbrowser.open("http://127.0.0.1:8766")
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
