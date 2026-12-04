#pragma once
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/gpio.h"
typedef int i2s_port_t;
typedef void *i2s_chan_handle_t;
typedef int i2s_role_t;
typedef int i2s_data_bit_width_t;
typedef int i2s_slot_mode_t;
#define I2S_NUM_0 0
#define I2S_NUM_1 1
#define I2S_ROLE_MASTER 1
#define I2S_DATA_BIT_WIDTH_16BIT 16
#define I2S_DATA_BIT_WIDTH_24BIT 24
#define I2S_DATA_BIT_WIDTH_32BIT 32
#define I2S_SLOT_MODE_MONO 1
#define I2S_SLOT_MODE_STEREO 2
#define I2S_GPIO_UNUSED (-1)
#define I2S_MCLK_MULTIPLE_384 384
typedef struct { int sample_rate_hz; int mclk_multiple; } i2s_std_clk_config_t;
typedef struct { i2s_data_bit_width_t data_bit_width; i2s_slot_mode_t slot_mode; } i2s_std_slot_config_t;
typedef struct { int mclk, bclk, ws, dout, din; struct { int mclk_inv,bclk_inv,ws_inv; } invert_flags; } i2s_std_gpio_config_t;
typedef struct { i2s_std_clk_config_t clk_cfg; i2s_std_slot_config_t slot_cfg; i2s_std_gpio_config_t gpio_cfg; } i2s_std_config_t;
typedef struct { i2s_port_t id; i2s_role_t role; } i2s_chan_config_t;
#define I2S_CHANNEL_DEFAULT_CONFIG(port_, role_) ((i2s_chan_config_t){.id=(port_),.role=(role_)})
#define I2S_STD_CLK_DEFAULT_CONFIG(rate_) ((i2s_std_clk_config_t){.sample_rate_hz=(rate_),.mclk_multiple=256})
#define I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(bits_, mode_) ((i2s_std_slot_config_t){.data_bit_width=(bits_),.slot_mode=(mode_)})
esp_err_t i2s_new_channel(const i2s_chan_config_t *, i2s_chan_handle_t *, i2s_chan_handle_t *);
esp_err_t i2s_channel_init_std_mode(i2s_chan_handle_t, const i2s_std_config_t *);
esp_err_t i2s_channel_enable(i2s_chan_handle_t);
esp_err_t i2s_channel_disable(i2s_chan_handle_t);
esp_err_t i2s_del_channel(i2s_chan_handle_t);
esp_err_t i2s_channel_write(i2s_chan_handle_t, const void *, size_t, size_t *, uint32_t);
