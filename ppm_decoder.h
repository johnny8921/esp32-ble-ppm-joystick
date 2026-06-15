#pragma once

#include <Arduino.h>

#include "app_config.h"

struct PpmFrame {
    uint16_t channels[APP_PPM_CHANNEL_COUNT];
    bool valid;
};

struct PpmDebugStats {
    uint32_t edge_count;
    uint32_t frame_count;
    uint32_t glitch_count;
    uint32_t sync_count;
    uint32_t reject_count;
    uint16_t last_delta_us;
    uint8_t  last_idx;
    uint8_t  gpio_level;
};

void ppm_decoder_begin();
bool ppm_decoder_get_frame(PpmFrame *out);
void ppm_decoder_get_debug(PpmDebugStats *out);
