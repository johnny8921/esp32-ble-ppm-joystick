#pragma once

// GPIO для входа PPM (после делителя 5V -> 3.3V).
#define APP_PPM_GPIO              4

// Сколько каналов в кадре PPM с вашего передатчика.
// На LA: число интервалов между импульсами после sync-паузы.
// Ваш сигнал: 3 интервала (~1.0, ~1.5, ~1.0 ms) -> 3 канала.
#define APP_PPM_CHANNEL_COUNT     3

// Типичный диапазон RC: 1000–2000 мкс, крайние положения до ~2100–2200.
#define APP_PPM_MIN_US            800
#define APP_PPM_MAX_US            2400
#define APP_PPM_CENTER_US         1500

// Пауза sync между кадрами. ДОЛЖНА быть больше APP_PPM_MAX_US!
// На вашем LA sync ~8 ms. Не ставьте 2000 — канал >1999 us ошибочно считался sync.
#define APP_PPM_SYNC_GAP_US       4000

// Игнорировать дребезг короче этого интервала.
#define APP_PPM_GLITCH_US         80

// 1: линия в покое HIGH, импульс LOW.
// Если на анализаторе наоборот — поставьте 0.
#define APP_PPM_ACTIVE_LOW        1

// 0: без внутренней подтяжки (лучше с делителем от 5V).
// 1: INPUT_PULLUP / INPUT_PULLDOWN.
#define APP_PPM_USE_INTERNAL_PULLUP 0

// Частота опроса / отправки HID.
#define APP_HID_REPORT_HZ         50

#define APP_BLE_DEVICE_NAME       "ESP32 PPM Joystick"
