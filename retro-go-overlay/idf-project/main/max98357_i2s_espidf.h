#pragma once

#include <stddef.h>
#include <stdint.h>

#include "driver/i2s_std.h"
#include "esp_err.h"

typedef struct {
    i2s_port_t port;
    gpio_num_t bclk_gpio;
    gpio_num_t ws_gpio;
    gpio_num_t data_gpio;
    uint32_t sample_rate_hz;
    i2s_data_bit_width_t bits_per_sample;
    int stereo;
} rh_max98357_config_t;

/* Initialize instances with RH_MAX98357_INITIALIZER before first use. */
#define RH_MAX98357_INITIALIZER {0}

typedef struct {
    i2s_chan_handle_t tx_channel;
    int initialized;
} rh_max98357_t;

/* MAX98357 I2S output adapter. All GPIOs must be verified by the caller. */
esp_err_t rh_max98357_init(rh_max98357_t *audio,
                           const rh_max98357_config_t *config);
esp_err_t rh_max98357_write(rh_max98357_t *audio,
                            const void *pcm_data, size_t byte_count,
                            size_t *bytes_written);
esp_err_t rh_max98357_deinit(rh_max98357_t *audio);
