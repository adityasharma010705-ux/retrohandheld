#include "max98357_i2s_espidf.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int fail_init, fail_enable;
static int disable_calls, delete_calls, write_calls;
static int fake_channel;
static i2s_std_config_t captured;
static uint8_t written_data[64];
static size_t written_size;

esp_err_t i2s_new_channel(const i2s_chan_config_t *cfg, i2s_chan_handle_t *tx, i2s_chan_handle_t *rx)
{
    assert(cfg && cfg->role == I2S_ROLE_MASTER && tx && !rx);
    *tx = &fake_channel; return ESP_OK;
}
esp_err_t i2s_channel_init_std_mode(i2s_chan_handle_t ch, const i2s_std_config_t *cfg)
{
    assert(ch == &fake_channel); captured = *cfg;
    return fail_init ? ESP_ERR_INVALID_STATE : ESP_OK;
}
esp_err_t i2s_channel_enable(i2s_chan_handle_t ch)
{
    assert(ch == &fake_channel);
    return fail_enable ? ESP_ERR_INVALID_STATE : ESP_OK;
}
esp_err_t i2s_channel_disable(i2s_chan_handle_t ch)
{ assert(ch == &fake_channel); ++disable_calls; return ESP_OK; }
esp_err_t i2s_del_channel(i2s_chan_handle_t ch)
{ assert(ch == &fake_channel); ++delete_calls; return ESP_OK; }
esp_err_t i2s_channel_write(i2s_chan_handle_t ch, const void *data, size_t size,
                            size_t *written, uint32_t timeout)
{
    assert(ch == &fake_channel && timeout == 1000);
    ++write_calls; assert(size <= sizeof(written_data));
    memcpy(written_data, data, size); written_size = size; *written = size;
    return ESP_OK;
}

static rh_max98357_config_t config(void)
{
    rh_max98357_config_t c = {
        .port=I2S_NUM_0, .bclk_gpio=4, .ws_gpio=5, .data_gpio=6,
        .sample_rate_hz=44100, .bits_per_sample=I2S_DATA_BIT_WIDTH_16BIT,
        .stereo=1
    };
    return c;
}

static void test_validation_and_init_cleanup(void)
{
    rh_max98357_t audio = RH_MAX98357_INITIALIZER;
    rh_max98357_config_t c = config();
    assert(rh_max98357_init(NULL, &c) == ESP_ERR_INVALID_ARG);
    c.data_gpio = c.ws_gpio;
    assert(rh_max98357_init(&audio, &c) == ESP_ERR_INVALID_ARG);
    c = config(); c.sample_rate_hz = 7999;
    assert(rh_max98357_init(&audio, &c) == ESP_ERR_INVALID_ARG);
    c = config(); fail_init = 1;
    assert(rh_max98357_init(&audio, &c) == ESP_ERR_INVALID_STATE);
    assert(delete_calls == 1);
    fail_init = 0; fail_enable = 1;
    assert(rh_max98357_init(&audio, &c) == ESP_ERR_INVALID_STATE);
    assert(delete_calls == 2);
    fail_enable = 0;
    assert(rh_max98357_init(&audio, &c) == ESP_OK);
    assert(audio.initialized);
    assert(captured.clk_cfg.sample_rate_hz == 44100);
    assert(captured.slot_cfg.slot_mode == I2S_SLOT_MODE_STEREO);
    assert(captured.gpio_cfg.bclk == 4 && captured.gpio_cfg.ws == 5 && captured.gpio_cfg.dout == 6);
    assert(rh_max98357_init(&audio, &c) == ESP_ERR_INVALID_STATE);
    assert(rh_max98357_deinit(&audio) == ESP_OK);
    assert(disable_calls == 1 && delete_calls == 3 && !audio.initialized);
}

static void test_direct_pcm_write(void)
{
    rh_max98357_t audio = RH_MAX98357_INITIALIZER;
    rh_max98357_config_t c = config();
    assert(rh_max98357_init(&audio, &c) == ESP_OK);
    const int16_t pcm[] = {1000, -1000, 32767, -32768};
    size_t bytes = 0;
    assert(rh_max98357_write(&audio, pcm, sizeof(pcm), &bytes) == ESP_OK);
    assert(bytes == sizeof(pcm) && written_size == sizeof(pcm));
    assert(memcmp(written_data, pcm, sizeof(pcm)) == 0);
    assert(write_calls == 1);
    assert(rh_max98357_write(&audio, pcm, 0, &bytes) == ESP_ERR_INVALID_ARG);
    assert(bytes == 0);
    assert(rh_max98357_deinit(&audio) == ESP_OK);
}

int main(void)
{
    test_validation_and_init_cleanup();
    test_direct_pcm_write();
    puts("MAX98357 ESP-IDF I2S adapter host tests passed");
    return 0;
}
