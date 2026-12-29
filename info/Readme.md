# 🇬🇧 MeshNTP_Station — OLED 128×64 UI Animation Simulators & Compact BLE Control Panel

A collection of standalone, browser-based HTML/JS simulators for prototyping **128×64 OLED** slide transitions and a lightweight **Web Bluetooth (BLE)** remote control panel for **MeshNTP_Station**.

---

## 📦 Included Files & Simulators

### 1. OLED 128×64 Transition & Slide Simulators (9 Standalone HTML Tools)
Interactive pixel-accurate HTML5 Canvas simulators for testing eye-morphing transitions (`RoboEyes` → Target Slide → `RoboEyes`) and slide layouts before flashing onto the ESP32:
* **Battery Transition (`test_battery.html` / Source 1):** Electrophorus machine & spark discharge animation (`Eyes → vertical posts with spheres → electric arc → Battery slide`).
* **BLE Transition (`test_ble.html` / Source 2):** Smooth transition animation from Mascot Eyes to the Bluetooth status screen (`Eyes ↔ BLE`).
* **3×3 Quick Launcher (`test_launcher.html` / Source 3):** Eye collapse into `^ ^` chevrons expanding into a strict 1:1 square 3×3 icon launcher grid (`Eyes ↔ Launcher`).
* **LoRa Radio Transition (`test_lora.html` / Source 4):** 4-phase animation splitting each eye vertically into halves emitting LoRa radio waves (`Eyes ↔ LoRa`).
* **Active Nodes Transition (`test_nodes.html` / Source 5):** Eye morphing (`о О → м` + antenna wave arcs) into the Nodes grid (`Eyes ↔ Nodes`).
* **Compass Radar Transition (`test_radar.html` / Source 6):** Bottom-up scanning waves and concentric radar rings converging onto eye dots (`Eyes ↔ Radar`).
* **NTP & DS3231 RTC Slide Simulator (`test_ntp_slide.html` / Source 7):** Live preview of the 5-source time & power monitor (`GPS`, `LoRa`, `NTP`, `Local`, `DS3231 RTC`) with seamless scrolling credits under the header and RTC toggle.
* **NTP Equator & Globe Transition (`test_ntp_anim.html` / Source 8):** 4-phase animation collapsing eyes into an equator line and spinning wireframe globe (`Eyes ↔ NTP`).
* **Wi-Fi Transition (`test_wifi.html` / Source 9):** Eye split morphing into a `"W"` glyph with traveling signal waves (`Eyes ↔ Wi-Fi`).

> **Simulator Controls:** Every transition test includes **Enter (`▶ Вход`)**, **Exit (`◀ Выход`)**, **Pause/Resume (`⏸ Пауза`)**, and phase/percentage progress indicators.

### 2. Compact Web Bluetooth Control Panel (`ble_mini_pult.html` / Source 10)
A lightweight, mobile-friendly offline BLE remote (`Mesh + NTP + AI BLE`) organized into 3 streamlined tabs:
* **Overview & Chat (`Обзор и Чат`):**
  * Live ESP32 clock, GPS satellite count, and positioning accuracy.
  * Indoor/outdoor weather summary and `LoRa RX/TX` packet counters.
  * Quick triggers: Node Scan (`Поиск нод`), Next Slide (`След. слайд`), Wake Jarvis (`Джарвис`), `Relay 1`, and `Relay 2`.
  * LoRa/Mesh broadcast chat and active nodes table (`Name`, `ID`, `Channel`, `Readings`, `RSSI`).
* **Controls & Display (`Управление и Экран`):**
  * OLED brightness slider (`5..255`), Auto/Manual carousel toggle (`А / Р`), color inversion, and alarm toggle.
  * Countdown timer control (seconds input, Start/Stop).
* **Radio 2.4G / Wi-Fi / Logs (`Радио 2.4G / Wi-Fi / Logs`):**
  * 2.4 GHz radio mode switcher (`0 - Enable Wi-Fi`, `2 - Pure LoRa / 2.4G OFF`), Wi-Fi credentials save, board reboot, and live System Logs viewer with Clear button.

---

## 🚀 How to Use
1. Open any `test_*.html` simulator directly in any desktop or mobile browser to inspect frame-by-frame OLED animations.
2. Open the BLE Control Panel in a Web Bluetooth-compatible browser (**Chrome**, **Edge**, or **Bluefy** on iOS) and click **`Подключить BLE`** to control your station offline without Wi-Fi.

---
---

# 🇷🇺 MeshNTP_Station — Симуляторы анимаций OLED 128×64 и компактный BLE-пульт

Набор автономных браузерных HTML/JS-симуляторов для отладки переходов **OLED-дисплея 128×64** и облегчённый **Web Bluetooth (BLE)** пульт управления для прошивки **MeshNTP_Station**.

---

## 📦 Состав файлов и симуляторов

### 1. Симуляторы слайдов и переходов OLED 128×64 (9 автономных HTML-инструментов)
Интерактивные попиксельные симуляторы на HTML5 Canvas для проверки морфинга глаз маскота (`RoboEyes` → Целевой слайд → `RoboEyes`) и вёрстки экранов без необходимости каждый раз перепрошивать ESP32:
* **Анимация «Батарея» (`test_battery.html` / Файл 1):** Электрофорная машина и искровой разряд (`Глаза → стойки с шарами → искра → слайд Батарея`).
* **Анимация «BLE» (`test_ble.html` / Файл 2):** Плавный переход от глаз маскота к экрану статуса Bluetooth (`Глаза ↔ BLE`).
* **Лаунчер 3×3 (`test_launcher.html` / Файл 3):** Схлопывание глаз в `^ ^` и разворачивание в сетку квадратных иконок 1:1 (`Глаза ↔ Лаунчер`).
* **Анимация «LoRa» (`test_lora.html` / Файл 4):** 4-фазное вертикальное деление глаз на половинки с расходящимися радиоволнами (`Глаза ↔ LoRa`).
* **Анимация «Ноды» (`test_nodes.html` / Файл 5):** Морфинг глаз (`о О → м` + волны антенны) в сетку активных узлов (`Глаза ↔ Ноды`).
* **Анимация «Радар» (`test_radar.html` / Файл 6):** Пролёт сканирующих волн снизу вверх и наезд колец радара на точки глаз (`Глаза ↔ Радар`).
* **Симулятор слайда NTP и RTC DS3231 (`test_ntp_slide.html` / Файл 7):** Предпросмотр монитора 5 источников времени (`GPS`, `LoRa`, `NTP`, `Я`, `DS3231 RTC`) с замкнутыми кинотитрами под шапкой и переключателем модуля RTC.
* **Анимация «Экватор и Глобус» (`test_ntp_anim.html` / Файл 8):** 4-фазное схлопывание глаз в линию экватора с вращающимся глобусом (`Глаза ↔ NTP`).
* **Анимация «Wi-Fi» (`test_wifi.html` / Файл 9):** Деление глаз с превращением в букву `W` и бегущими волнами сигнала (`Глаза ↔ Wi-Fi`).

> **Управление в симуляторах:** В каждом тесте доступны кнопки **«▶ Вход»**, **«◀ Выход»**, **«⏸ Пауза»**, а также индикатор текущей фазы и процента выполнения.

### 2. Компактный BLE-пульт управления (`ble_mini_pult.html` / Файл 10)
Облегчённый офлайн-пульт (`Mesh + NTP + AI BLE`) для смартфонов и ПК с 3 основными вкладками:
* **Обзор и Чат:**
  * Текущее время ESP32, количество спутников GPS и точность координат.
  * Сводка погоды (дом/улица) и счётчики пакетов `LoRa RX/TX`.
  * Кнопки быстрых команд: «Поиск нод», «След. слайд», «Джарвис», «Реле 1» и «Реле 2».
  * Отправка сообщений в общий чат LoRa/Mesh и таблица активных нод (`Имя`, `ID`, `Канал`, `Показания`, `RSSI`).
* **Управление и Экран:**
  * Регулировка яркости OLED (`5..255`), переключение режима карусели (`А / Р`), инверсия цвета и управление будильником.
  * Управление таймером обратного отсчёта (ввод секунд, Старт / Стоп).
* **Радио 2.4G / Wi-Fi / Logs:**
  * Переключение режима радиомодуля 2.4 ГГц (`0 - Включить Wi-Fi`, `2 - ВЫКЛ 2.4G / Чистый LoRa`), сохранение настроек Wi-Fi, перезагрузка платы и просмотр системного журнала с кнопкой очистки.

---

## 🚀 Как использовать
1. Откройте любой файл симулятора `test_*.html` в браузере на ПК или смартфоне для покадрового просмотра анимаций OLED.
2. Откройте BLE-пульт в браузере с поддержкой Web Bluetooth (**Chrome**, **Edge** или **Bluefy** на iOS) и нажмите **«Подключить BLE»** для управления станцией без Wi-Fi.

