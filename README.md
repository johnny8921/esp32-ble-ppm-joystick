# ESP32 BLE PPM Joystick (Arduino)

Прошивка для **ESP32-PICO-D4**: читает **4-канальный PPM** с RC-передатчика и отдаёт оси в **Windows** как **Bluetooth LE джойстик**.

Собрано на **Arduino** (ESP32 core) + библиотека [ESP32-BLE-Gamepad](https://github.com/lemmingDev/ESP32-BLE-Gamepad).

## Схема

```
RC передатчик (PPM 5V) → делитель → GPIO4 → ESP32 → BLE HID → Windows
```

| Сигнал | ESP32 |
|--------|--------|
| PPM (через делитель) | GPIO **4** |
| GND | GND |

> **5 V на GPIO нельзя** — только через делитель до ~3.3 V.

## Установка (Arduino IDE)

1. Установите [Arduino IDE 2.x](https://www.arduino.cc/en/software).
2. **Файл → Настройки → Дополнительные URL плат** — добавьте:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. **Инструменты → Плата → Менеджер плат** → установите **esp32** (Espressif Systems).
4. **Скетч → Подключить библиотеку → Управлять библиотеками** → найдите и установите **ESP32-BLE-Gamepad** (автор lemmingdev).
5. Откройте папку `esp32-ble-ppm-joystick` и файл `esp32-ble-ppm-joystick.ino`.
6. Настройки платы:
   - **Плата:** ESP32 Dev Module
   - **Upload Speed:** 921600 (или 115200 при ошибках)
   - **Порт:** ваш COM-порт
7. **Загрузить**.

## Установка (PlatformIO)

```bash
pio run -t upload
pio device monitor
```

Библиотека подтянется из `platformio.ini` автоматически.

## Serial Monitor (115200)

При работе раз в секунду:

```
PPM us: 1500 1500 1000 2000 | BLE connected
```

Если PPM не приходит:

```
No PPM frames yet — check GND, GPIO4, divider, transmitter on
```

## Подключение к Windows

1. Загрузите прошивку.
2. **Параметры → Bluetooth → Добавить устройство**.
3. Выберите **ESP32 PPM Joystick**.
4. Проверка: `Win+R` → `joy.cpl`.

## Маппинг каналов

| PPM | HID ось |
|-----|---------|
| 1 | X |
| 2 | Y |
| 3 | Z |
| 4 | Rz |

900–2100 µs → −32767…+32767 (центр ~1500 µs).

Параметры — в `app_config.h`.

## Файлы

```
esp32-ble-ppm-joystick.ino   — setup / loop, BLE gamepad
ppm_decoder.cpp/h            — декодер PPM (GPIO interrupt)
app_config.h                 — GPIO, тайминги, имя BLE
platformio.ini               — сборка через PlatformIO (опционально)
```
