#include <BleGamepad.h>

#include "app_config.h"
#include "ppm_decoder.h"

BleGamepad bleGamepad(APP_BLE_DEVICE_NAME, "Espressif", 100);

static int16_t ppm_to_axis(uint16_t us)
{
    if (us < APP_PPM_MIN_US) {
        us = APP_PPM_MIN_US;
    } else if (us > APP_PPM_MAX_US) {
        us = APP_PPM_MAX_US;
    }
    return (int16_t)map(us, APP_PPM_MIN_US, APP_PPM_MAX_US, -32767, 32767);
}

static void ble_gamepad_begin()
{
    BleGamepadConfiguration config;
    config.setControllerType(CONTROLLER_TYPE_JOYSTICK);
    config.setAutoReport(true);
    config.setButtonCount(0);
    config.setHatSwitchCount(0);
    config.setWhichSpecialButtons(false, false, false, false, false, false, false, false);
  // X, Y, Z, RX, RY, RZ, S1, S2
    config.setWhichAxes(true, true, true, false, false, true, false, false);
    config.setAxesMin(-32767);
    config.setAxesMax(32767);

    bleGamepad.begin(&config);
}

void setup()
{
    Serial.begin(115200);
    delay(500);

    Serial.println("ESP32 BLE PPM Joystick (Arduino)");
    ppm_decoder_begin();
    ble_gamepad_begin();

    Serial.printf("Pair '%s' in Windows Bluetooth settings.\n", APP_BLE_DEVICE_NAME);
}

void loop()
{
    static uint32_t frames = 0;
    static uint32_t last_log_ms = 0;
    static uint32_t last_edge_snapshot = 0;
    static bool warned_no_ppm = false;

    PpmFrame frame;
    if (ppm_decoder_get_frame(&frame)) {
        frames++;
        warned_no_ppm = false;

        if (bleGamepad.isConnected()) {
            bleGamepad.setX(ppm_to_axis(frame.channels[0]));
            bleGamepad.setY(ppm_to_axis(frame.channels[1]));
            bleGamepad.setZ(ppm_to_axis(frame.channels[2]));
#if APP_PPM_CHANNEL_COUNT >= 4
            bleGamepad.setRZ(ppm_to_axis(frame.channels[3]));
#else
            bleGamepad.setRZ(0);
#endif
        }

        const uint32_t now_ms = millis();
        if (now_ms - last_log_ms >= 1000) {
            last_log_ms = now_ms;
            Serial.printf("PPM us:");
            for (int i = 0; i < APP_PPM_CHANNEL_COUNT; i++) {
                Serial.printf(" %u", frame.channels[i]);
            }
            Serial.printf(" | BLE %s\n",
                          bleGamepad.isConnected() ? "connected" : "waiting");
        }
    }

    const uint32_t now_ms = millis();
    if (now_ms - last_log_ms >= 1000) {
        last_log_ms = now_ms;

        PpmDebugStats dbg;
        ppm_decoder_get_debug(&dbg);
        const uint32_t edges_per_sec = dbg.edge_count - last_edge_snapshot;
        last_edge_snapshot = dbg.edge_count;

        if (frames == 0) {
            Serial.printf("DBG edges/s=%lu last_d=%u us idx=%u gpio=%u | "
                          "sync=%lu reject=%lu glitch=%lu frames=%lu\n",
                          (unsigned long)edges_per_sec,
                          dbg.last_delta_us,
                          dbg.last_idx,
                          dbg.gpio_level,
                          (unsigned long)dbg.sync_count,
                          (unsigned long)dbg.reject_count,
                          (unsigned long)dbg.glitch_count,
                          (unsigned long)dbg.frame_count);

            if (!warned_no_ppm && now_ms >= 3000) {
                warned_no_ppm = true;
                if (edges_per_sec == 0) {
                    Serial.println("Hint: edges/s=0 -> no GPIO interrupts. Check wiring, polarity (APP_PPM_ACTIVE_LOW), try pullup=1");
                } else if (dbg.reject_count > dbg.sync_count) {
                    Serial.println("Hint: many rejects -> wrong pulse spacing. Measure ms between falling edges on LA");
                } else if (dbg.sync_count == 0) {
                    Serial.println("Hint: no sync gaps seen -> lower APP_PPM_SYNC_GAP_US or check signal format");
                } else if (dbg.last_idx == APP_PPM_CHANNEL_COUNT && dbg.frame_count == 0) {
                    Serial.printf("Hint: idx stuck at %u — try APP_PPM_CHANNEL_COUNT=%u in app_config.h\n",
                                  dbg.last_idx, dbg.last_idx);
                } else {
                    Serial.println("Hint: edges arrive but frame not built -> check channel count in app_config.h");
                }
            }
        }
    }

    delay(1000 / APP_HID_REPORT_HZ);
}
