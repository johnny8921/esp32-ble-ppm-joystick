#include "ppm_decoder.h"

#include <cstring>

#include "esp_timer.h"
#include "freertos/portmacro.h"

static portMUX_TYPE s_ppm_lock = portMUX_INITIALIZER_UNLOCKED;

static volatile int64_t s_last_edge_us;
static volatile uint8_t s_channel_idx;
static volatile uint16_t s_frame_channels[APP_PPM_CHANNEL_COUNT];
static uint16_t s_channels[APP_PPM_CHANNEL_COUNT];
static volatile bool s_frame_valid;

static volatile uint32_t s_edge_count;
static volatile uint32_t s_frame_count;
static volatile uint32_t s_glitch_count;
static volatile uint32_t s_sync_count;
static volatile uint32_t s_reject_count;
static volatile uint16_t s_last_delta_us;
static volatile uint8_t s_last_idx;

static void IRAM_ATTR ppm_commit_frame()
{
    portENTER_CRITICAL_ISR(&s_ppm_lock);
    memcpy((void *)s_channels, (const void *)s_frame_channels, sizeof(s_channels));
    s_frame_valid = true;
    s_frame_count++;
    portEXIT_CRITICAL_ISR(&s_ppm_lock);
}

static void IRAM_ATTR ppm_isr()
{
    const int64_t now = esp_timer_get_time();
    const int64_t delta = now - s_last_edge_us;
    s_last_edge_us = now;
    s_edge_count++;
    s_last_delta_us = (uint16_t)delta;
    s_last_idx = s_channel_idx;

    if (delta < APP_PPM_GLITCH_US) {
        s_glitch_count++;
        return;
    }

    if (delta > APP_PPM_SYNC_GAP_US) {
        s_sync_count++;
        s_channel_idx = 0;
        return;
    }

    if (delta < APP_PPM_MIN_US) {
        s_reject_count++;
        return;
    }

    uint16_t channel_us = (uint16_t)delta;
    if (channel_us > APP_PPM_MAX_US) {
        channel_us = APP_PPM_MAX_US;
    }

    if (s_channel_idx < APP_PPM_CHANNEL_COUNT) {
        s_frame_channels[s_channel_idx++] = channel_us;
        s_last_idx = s_channel_idx;

        if (s_channel_idx >= APP_PPM_CHANNEL_COUNT) {
            ppm_commit_frame();
            s_channel_idx = 0;
        }
    }
}

void ppm_decoder_begin()
{
#if APP_PPM_ACTIVE_LOW
  #if APP_PPM_USE_INTERNAL_PULLUP
    pinMode(APP_PPM_GPIO, INPUT_PULLUP);
  #else
    pinMode(APP_PPM_GPIO, INPUT);
  #endif
    attachInterrupt(digitalPinToInterrupt(APP_PPM_GPIO), ppm_isr, FALLING);
#else
  #if APP_PPM_USE_INTERNAL_PULLUP
    pinMode(APP_PPM_GPIO, INPUT_PULLDOWN);
  #else
    pinMode(APP_PPM_GPIO, INPUT);
  #endif
    attachInterrupt(digitalPinToInterrupt(APP_PPM_GPIO), ppm_isr, RISING);
#endif

    s_last_edge_us = esp_timer_get_time();

    Serial.printf("PPM GPIO%d, idle=%d (expect %d), active_low=%d, pullup=%d\n",
                  APP_PPM_GPIO,
                  digitalRead(APP_PPM_GPIO),
                  APP_PPM_ACTIVE_LOW ? HIGH : LOW,
                  APP_PPM_ACTIVE_LOW,
                  APP_PPM_USE_INTERNAL_PULLUP);
    Serial.printf("PPM limits: ch %u..%u us, sync > %u us\n",
                  APP_PPM_MIN_US, APP_PPM_MAX_US, APP_PPM_SYNC_GAP_US);
}

bool ppm_decoder_get_frame(PpmFrame *out)
{
    if (out == nullptr) {
        return false;
    }

    bool valid = false;

    portENTER_CRITICAL(&s_ppm_lock);
    if (s_frame_valid) {
        memcpy(out->channels, s_channels, sizeof(out->channels));
        valid = true;
        s_frame_valid = false;
    }
    portEXIT_CRITICAL(&s_ppm_lock);

    out->valid = valid;
    return valid;
}

void ppm_decoder_get_debug(PpmDebugStats *out)
{
    if (out == nullptr) {
        return;
    }

    out->edge_count = s_edge_count;
    out->frame_count = s_frame_count;
    out->glitch_count = s_glitch_count;
    out->sync_count = s_sync_count;
    out->reject_count = s_reject_count;
    out->last_delta_us = s_last_delta_us;
    out->last_idx = s_last_idx;
    out->gpio_level = digitalRead(APP_PPM_GPIO);
}
