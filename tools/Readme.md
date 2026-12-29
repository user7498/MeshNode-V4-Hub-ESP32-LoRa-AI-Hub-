# 🇬🇧 MeshNTP_Station — PC Gateways, AI Bridges & NodeDB Tools

A collection of companion Python bridges and web utilities for **MeshNTP_Station**, enabling local LLM integration (**J.A.R.V.I.S.** via KoboldCPP), Meshtastic LAN telemetry/chat bridging, and direct `NodeDB` extraction.

---

## 📦 Included Tools & Scripts

### 1. Wi-Fi HTTP AI Bridge (`jarvis_wifi_bridge.py` / Source 1)
Connects the ESP32 smart clock/station (`192.168.88.10`) to a local **KoboldCPP** OpenAI-compatible API (`http://localhost:5001/v1/chat/completions`) over Wi-Fi.
* **How it works:** Polls `/api/ai_poll` every 1.5s, fetches live station context (`/api/state` — indoor/outdoor weather, power status, and active sensor nodes), generates concise Russian responses (up to 170 chars, plain text without Markdown/emojis for OLED & LoRa compatibility), and posts replies back to `/api/ai_reply`.
* **Heartbeat & Wake:** Sends periodic keep-alive pings every 15s and responds immediately to `WAKE_JARVIS` triggers.
* **Dependencies:** Python 3 standard library only (`urllib`, `json`, `time`).

### 2. Meshtastic TCP AI & Telemetry Bridge (`jarvis_meshtastic_tcp.py` / Source 2)
Connects directly to a Meshtastic node (`192.168.88.20`) via TCP (`meshtastic.tcp_interface`) so **J.A.R.V.I.S.** can listen and reply directly in the LoRa mesh radio network.
* **Live Telemetry Context:** Listens to `TELEMETRY_APP` packets (temperature, humidity, barometric pressure, battery level) and feeds current sensor readings into the LLM system prompt.
* **Smart Mesh Replies:** Responds to direct messages (`toId == my_id`) or public channel messages mentioning `"джарвис"`, automatically splitting long replies into 200-byte LoRa chunks.
* **Dependencies:** `pip install meshtastic pypubsub`.

### 3. USB Serial AI Bridge (`jarvis_serial_bridge.py` / Source 3)
Connects the ESP32 board (e.g., Heltec V4 on `COM4` at `115200` baud) to **KoboldCPP** over USB UART without requiring Wi-Fi.
* **How it works:** Exchanges newline-delimited JSON packets (`{"ai_ask": "..."}` / `{"ai_name": "Джарвис", "ai_say": "..."}`) over Serial with 15-second keep-alive heartbeats.
* **Dependencies:** `pip install pyserial`.

### 4. Meshtastic `NodeDB` HTTP JSON Bridge (`mesh_bridge.py` / Source 4)
Acts as a lightweight HTTP proxy (`http://0.0.0`) that pulls the full `NodeDB` from a Meshtastic node (`192.168.88.20`) via TCP and exposes it as a CORS-enabled JSON endpoint (`/json/nodes` and `/api/nodes`).
* **1:1 Firmware Compatibility:** Outputs node records (`id`, `sn`, `ln`, `via`, `lat`, `lon`, `rl`, `hw`, `pk`) formatted identically to `importNodeDbFile` and `/api/nodedb_import` in **MeshNTP_Station**.
* **Dependencies:** `pip install meshtastic`.

### 5. Meshtastic Direct Monitor (`monitor.html` / Webpage)
A standalone, zero-dependency single-file web utility (HTML + Vanilla JS) for direct browser polling of Meshtastic nodes over LAN HTTP Protobuf API (`/api/v1/toradio` and `/api/v1/fromradio`).
* **Features:**
  * **Update Base (`Обновить базу`):** Fetches and decodes binary `FromRadio` node packets directly in the browser.
  * **Save JSON (`Сохранить JSON`):** Exports cached nodes to `nodedb_<IP>.json` ready for firmware import.
  * **Clear Cache (`Очистить кэш`):** Resets local browser `localStorage` node cache in one click.
* **CORS Tip:** Host directly in ESP32 `LittleFS` (`/api/fs_get?drv=lfs&f=/monitor.html`) or serve via a local HTTP server (`python -m http.server 8090`).

---

## ⚙️ Quick Start

1. Start **KoboldCPP** locally on port `5001` (`http://localhost:5001`).
2. Install optional Python dependencies for TCP/Serial bridges:
   ```bash
   pip install meshtastic pypubsub pyserial
   ```
3. Update `CLOCK_IP` (`192.168.88.10`), `NODE_IP` (`192.168.88.20`), or `COM_PORT` (`COM4`) at the top of the chosen script and run it with `python <script_name>.py`.

---
---

# 🇷🇺 MeshNTP_Station — ПК-шлюзы, ИИ-мосты и утилиты NodeDB

Набор вспомогательных Python-скриптов и веб-инструментов для прошивки **MeshNTP_Station**: подключение локальной нейросети (**Джарвис** через KoboldCPP), шлюз телеметрии и чата Meshtastic, а также прямая выгрузка базы узлов `NodeDB`.

---

## 📦 Описание файлов и утилит

### 1. Wi-Fi HTTP ИИ-мост (`jarvis_wifi_bridge.py` / Файл 1)
Связывает умные часы/станцию на ESP32 (`192.168.88.10`) по Wi-Fi с локальным сервером **KoboldCPP** (`http://localhost:5001/v1/chat/completions`).
* **Принцип работы:** Опрашивает `/api/ai_poll` каждые 1.5 сек, забирает актуальный контекст со станции (`/api/state` — погода дома и на улице, статус питания, показания узлов), формирует краткий ответ (до 170 символов без Markdown и смайликов для корректного вывода на OLED и в LoRa) и отправляет его обратно на `/api/ai_reply`.
* **Пинг и пробуждение:** Отправляет heartbeat-пакеты каждые 15 сек и мгновенно отвечает на команду пробуждения `WAKE_JARVIS`.
* **Зависимости:** Только стандартная библиотека Python 3 (`urllib`, `json`, `time`).

### 2. Meshtastic TCP ИИ-мост с телеметрией (`jarvis_meshtastic_tcp.py` / Файл 2)
Подключается напрямую к ноде Meshtastic (`192.168.88.20`) по TCP (`meshtastic.tcp_interface`), выводя **Д.Ж.А.Р.В.И.С.** непосредственно в радиоэфир LoRa.
* **Учёт метеоданных сети:** Перехватывает пакеты `TELEMETRY_APP` (температура, влажность, давление, заряд АКБ) и передаёт свежие данные с датчиков в системный промпт нейросети.
* **Умные ответы в эфир:** Отвечает на личные сообщения (`toId == my_id`) или сообщения в общем канале с упоминанием слова `«джарвис»`, автоматически разбивая длинный ответ на фрагменты по 200 байт.
* **Зависимости:** `pip install meshtastic pypubsub`.

### 3. USB Serial ИИ-мост (`jarvis_serial_bridge.py` / Файл 3)
Соединяет плату ESP32 (например, Heltec V4 на порту `COM4`, скорость `115200`) с **KoboldCPP** по кабелю USB UART без использования Wi-Fi.
* **Принцип работы:** Обменивается построчными JSON-пакетами (`{"ai_ask": "..."}` / `{"ai_name": "Джарвис", "ai_say": "..."}`) через COM-порт с поддержанием связи каждые 15 секунд.
* **Зависимости:** `pip install pyserial`.

### 4. HTTP JSON-мост базы узлов `NodeDB` (`mesh_bridge.py` / Файл 4)
Лёгкий HTTP-сервер (`http://0.0.0`), который считывает всю базу `NodeDB` с платы Meshtastic (`192.168.88.20`) по TCP и отдаёт её в формате JSON с заголовками CORS по адресам `/json/nodes` и `/api/nodes`.
* **Совместимость 1-в-1 с прошивкой:** Формирует ключи (`id`, `sn`, `ln`, `via`, `lat`, `lon`, `rl`, `hw`, `pk`), полностью совместимые с импортом `importNodeDbFile` и `/api/nodedb_import` в **MeshNTP_Station**.
* **Зависимости:** `pip install meshtastic`.

### 5. Прямой веб-монитор Meshtastic (`monitor.html` / Веб-утилита)
Автономный однофайловый инструмент (HTML + чистый JS без внешних библиотек) для прямого опроса узлов Meshtastic в локальной сети через HTTP Protobuf API (`/api/v1/toradio` и `/api/v1/fromradio`).
* **Возможности:**
  * **Обновить базу:** Запрашивает и декодирует бинарные пакеты `FromRadio` прямо в браузере.
  * **Сохранить JSON:** Выгружает накопленный список узлов в файл `nodedb_<IP>.json` для импорта в станцию.
  * **Очистить кэш:** Сбрасывает сохранённую базу в `localStorage` браузера в один клик.
* **Обход CORS:** Загрузите файл в память `LittleFS` платы ESP32 (`/api/fs_get?drv=lfs&f=/monitor.html`) или откройте через локальный веб-сервер (`python -m http.server 8090`).

---

## ⚙️ Быстрый запуск

1. Запустите **KoboldCPP** локально на порту `5001` (`http://localhost:5001`).
2. Установите зависимости для TCP и Serial мостов:
   ```bash
   pip install meshtastic pypubsub pyserial
   ```
3. Укажите актуальные `CLOCK_IP` (`192.168.88.10`), `NODE_IP` (`192.168.88.20`) или `COM_PORT` (`COM4`) в начале выбранного скрипта и запустите его командой `python <имя_скрипта>.py`.
