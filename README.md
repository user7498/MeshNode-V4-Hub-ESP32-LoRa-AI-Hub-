# 📡 MeshNode V4 Hub — Smart LoRa, GPS, NTP, and AI Hub on ESP32-S3
# MeshNode-V4-Hub-ESP32-LoRa-AI-Hub-
A smart LoRa/GPS/NTP weather hub and assistant based on ESP32-S3 (Heltec V4) with a web portal and AI integration (KoboldCpp).


A multifunctional standalone node and home server based on **ESP32-S3** (optimized for **Heltec WiFi LoRa 32 V4**), combining long-range radio communication, a local precision time server, a weather station, and a gateway for a voice AI assistant.

## Concept:
I have an IRIT IR-609 clock that I had the idea to revive, though its internals are not suitable for direct connection to an ESP32. I also have a toy — a Meshtastic Heltec WiFi LoRa 32 V4 node (revision HTIT-WB32LAF V4.3, ESP32-S3 chip + SX1262 + external FEM KCT8103L amplifier). Therefore, there is a desire to make it look clean without changing its exterior, at least visually.
During the development of the project, additional use cases for an ESP32-based module emerged, which led to the evolution of the project itself and the idea of a more unified firmware capable of running on an ESP32 chip even without LoRa 32.

## ✨ Key Features

* **🛰 Local NTP Server (Stratum 1 / Stratum 2):** Distributes accurate time across the home local network via UDP (port 123), synchronizing via GPS/GLONASS satellites or internet pools.
* **📻 LoRa Radio Network (SX1262):** Exchanges telemetry (temperature, humidity, pressure) and text messages with neighboring nodes. Supports displaying remote nodes on the screen.
* **🌦 Weather Station (Indoor + Outdoor):** Supports local I2C sensors (**BME280 / BMP280**, **AHT10 / AHT20**) and automatically fetches weather forecasts by coordinates via the Open-Meteo API.
* **🤖 AI Assistant Gateway (KoboldCpp / Voice Bridge):** Sends prompts directly from the web chat to a local neural network on a PC, displays responses on the screen, and forwards incoming LoRa messages to the PC for text-to-speech playback.
* **🖥 Flexible Display System & Carousel:**
  * Built-in OLED (system summary or screen mirroring mode).
  * External screens: I2C/SPI OLED (`SSD1306`, `SH1106`), color TFT (`ST7789`, `ST7735`), or **UART-Bridge** (JSON stream output for large panels and TVs).
  * Customizable slide carousel: animated mascot "Face", NTP clock, weather, and chat.
* **🏠 Smart Home & Organizer:** Controls two relays, built-in alarm clock, countdown timer, and buzzer support.
* **🌐 Full-Featured Web Portal & USB Console:** All settings (pins, frequencies, Wi-Fi, displays) can be changed via browser without reflashing. When Wi-Fi is unavailable, fallback control is accessible via USB Serial Monitor.

---

## 🛠 Hardware & Default Pinout (Heltec V4)

| Peripheral | Interface | Default Pins (GPIO) |
| :--- | :--- | :--- |
| **LoRa SX1262** | SPI | CS: `8`, DIO1: `14`, RST: `12`, BUSY: `13`, SCK: `9`, MISO: `11`, MOSI: `10` |
| **Built-in OLED** | I2C (Wire 0) | SDA: `17`, SCL: `18`, RST: `21` |
| **GPS / GNSS** | UART 1 | RX: `42`, TX: `41`, Power (PWR): `34` |
| **Weather Sensors** | I2C (Wire 1) | SDA: `17`, SCL: `18` |
| **External Display** | SPI / I2C / UART | MOSI/SDA: `45`, SCLK/SCL: `47`, CS: `48`, DC: `15`, RST: `16`, BL: `6` |

> *Note: All pins can be reassigned in the web interface under the "Mesh & Modules" and "External Sensors / Displays" tabs.*

---

## 📦 Required Libraries

To compile the project in **Arduino IDE** or **PlatformIO**, install the following libraries:
1. **RadioLib** (v7.0 and higher) — for working with SX1262. (In practice, it was discovered only at the 12th release that library v7.1.2 works without issues, whereas with other versions the LoRa module refuses to function properly and see the network.)
2. **U8g2** — graphics rendering for monochrome OLED displays.
3. **Adafruit GFX Library**, **Adafruit ST7735 and ST7789 Library** — support for color TFT screens.
4. **TinyGPSPlus** — NMEA data parsing from the GPS module.

---

## 🚀 Quick Start

1. Clone the repository or download the source code archive.
2. Open the project (main `.ino` / `.cpp` file and header files `Config.h`, `Display_UI.h`, `LoRa_Weather.h`, `Sensors_NTP.h`, `Web_Portal.h`).
3. *(Optional)* In `Config.h`, specify your home network credentials:
   ```cpp
   #define DEFAULT_WIFI_SSID "Your_WiFi_Name"
   #define DEFAULT_WIFI_PASS "Your_WiFi_Password"
   ```
4. Select the **ESP32S3 Dev Module** (or **Heltec WiFi LoRa 32(V3/V4)**) board in your IDE, connect the board via USB, and upload the firmware.
5. If Wi-Fi was not configured in advance, open **Serial Monitor** (baud rate `115200`) and enter the command:
   ```text
   wifi NetworkName NetworkPassword
   ```
6. Find the device's IP address on the built-in screen or in the Serial Monitor and open it in your browser (`http://<IP-address>`).

---

## ⚠️ Important Build Note

Before the first compilation, make sure that field and function names across all header files match each other (for example, sensor flags `baroSensorType`/`humSensorType` in `Config.h` and message-sending functions `sendLoraChatMessage` in `LoRa_Weather.h`).

## 📄 License
This project is distributed under the open-source **MIT** license. You are free to use, modify, and distribute the code.


======================================================================================================================


##  На Русском

# 📡 MeshNode V4 Hub — Умный LoRa, GPS, NTP и AI-хаб на ESP32-S3
# MeshNode-V4-Hub-ESP32-LoRa-AI-Hub-
Умный LoRa/GPS/NTP метео-хаб и ассистент на базе ESP32-S3 (Heltec V4) с веб-порталом и интеграцией ИИ (KoboldCpp).


Многофункциональный автономный узел и домашний сервер на базе **ESP32-S3** (оптимизирован под **Heltec WiFi LoRa 32 V4**), объединяющий в себе радиосвязь дальнего действия, локальный сервер точного времени, метеостанцию и шлюз для голосового ИИ-ассистента.

## Идея:
В наличии часы IRIT IR-609, которые идея реанимировать, но внутренности не подходят для прямого соединения с ESP 32. Так же есть игрушка - нода Meshtastic Heltec WiFi LoRa 32 V4 (ревизия HTIT-WB32LAF V4.3, чип ESP32-S3 + SX1262 + внешний усилитель FEM KCT8103L). Потому есть желание сделать по красоте не меняя внешний облик, хотя бы визуально.
Во время разработки проекта возникали дополнительные варианты использования модуля на базе чипа ESP32, что привело и к развитию самого проекта и идее более унифицированной прошивки для работами модуля на чипе ESP32 и даже без без LoRa 32.

## ✨ Основные возможности

* **🛰 Локальный NTP-сервер (Stratum 1 / Stratum 2):** Раздаёт точное время в домашнюю локальную сеть по UDP (порт 123), синхронизируясь по спутникам GPS/ГЛОНАСС или интернет-пулам.
* **📻 Радиосеть LoRa (SX1262):** Обмен телеметрией (температура, влажность, давление) и текстовыми сообщениями с соседними узлами. Поддержка отображения удалённых узлов на экране.
* **🌦 Метеостанция (Дом + Улица):** Поддержка локальных I2C-датчиков (**BME280 / BMP280**, **AHT10 / AHT20**) и автоматическая загрузка прогноза погоды по координатам через Open-Meteo API.
* **🤖 Шлюз для ИИ-ассистента (KoboldCpp / Голосовой мост):** Прямая отправка запросов из веб-чата в локальную нейросеть на ПК, вывод ответов на экран и пересылка входящих LoRa-сообщений на ПК для озвучки.
* **🖥 Гибкая система дисплеев и карусель:**
  * Встроенный OLED (режим системной сводки или дублирования).
  * Внешние экраны: I2C/SPI OLED (`SSD1306`, `SH1106`), цветные TFT (`ST7789`, `ST7735`) или **UART-Bridge** (вывод JSON-потока для крупных панелей и ТВ).
  * Настраиваемая карусель слайдов: анимированное «Лицо» маскота, NTP-часы, погода и чат.
* **🏠 Умный дом и органайзер:** Управление двумя реле, встроенный будильник, таймер обратного отсчёта и поддержка зуммера.
* **🌐 Полноценный Веб-портал и USB-консоль:** Все настройки (пины, частоты, Wi-Fi, экраны) меняются через браузер без перепрошивки. При отсутствии Wi-Fi доступно резервное управление через Serial Monitor по USB.

---

## 🛠 Аппаратная часть и распиновка по умолчанию (Heltec V4)

| Периферия | Интерфейс | Пины по умолчанию (GPIO) |
| :--- | :--- | :--- |
| **LoRa SX1262** | SPI | CS: `8`, DIO1: `14`, RST: `12`, BUSY: `13`, SCK: `9`, MISO: `11`, MOSI: `10` |
| **Встроенный OLED** | I2C (Wire 0) | SDA: `17`, SCL: `18`, RST: `21` |
| **GPS / GNSS** | UART 1 | RX: `42`, TX: `41`, Питание (PWR): `34` |
| **Метеодатчики** | I2C (Wire 1) | SDA: `17`, SCL: `18` |
| **Внешний дисплей** | SPI / I2C / UART | MOSI/SDA: `45`, SCLK/SCL: `47`, CS: `48`, DC: `15`, RST: `16`, BL: `6` |

> *Примечание: Все пины можно переопределить в веб-интерфейсе во вкладках «Мешка и Модули» и «Внешние датчики / Экраны».*

---

## 📦 Необходимые библиотеки

Для компиляции проекта в **Arduino IDE** или **PlatformIO** установите следующие библиотеки:
1. **RadioLib** (v7.0 и выше) — работа с SX1262. (По факту выяснилось только на 12 релизе, что без проблем работает библиотека v 7.1.2, с остальными же модуль ЛоРа отказывается адекватно работать и видеть сеть.
2. **U8g2** — вывод графики на монохромные OLED-дисплеи.
3. **Adafruit GFX Library**, **Adafruit ST7735 and ST7789 Library** — поддержка цветных TFT-экранов.
4. **TinyGPSPlus** — парсинг NMEA-данных с GPS-модуля.

---

## 🚀 Быстрый старт

1. Клонируйте репозиторий или скачайте архив с исходным кодом.
2. Откройте проект (основной файл `.ino` / `.cpp` и заголовочные файлы `Config.h`, `Display_UI.h`, `LoRa_Weather.h`, `Sensors_NTP.h`, `Web_Portal.h`).
3. *(Опционально)* В файле `Config.h` укажите данные вашей домашней сети:
   ```cpp
   #define DEFAULT_WIFI_SSID "Имя_вашего_WiFi"
   #define DEFAULT_WIFI_PASS "Пароль_от_WiFi"
   ```
4. Выберите в IDE плату **ESP32S3 Dev Module** (или **Heltec WiFi LoRa 32(V3/V4)**), подключите плату по USB и загрузите прошивку.
5. Если Wi-Fi не был задан заранее, откройте **Serial Monitor** (скорость `115200`) и введите команду:
   ```text
   wifi ИмяСети ПарольСети
   ```
6. Узнайте IP-адрес устройства на встроенном экране или в мониторе порта и откройте его в браузере (`http://<IP-адрес>`).

---

## ⚠️ Важное примечание по сборке 

Перед первой компиляцией убедитесь, что имена полей и функций во всех заголовочных файлах согласованы между собой (например, флаги датчиков `baroSensorType`/`humSensorType` в `Config.h` и функции отправки сообщений `sendLoraChatMessage` в `LoRa_Weather.h`).

## 📄 Лицензия
Проект распространяется под открытой лицензией **MIT**. Вы можете свободно использовать, модифицировать и распространять код.

