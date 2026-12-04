#include "max98357_i2s_espidf.h"
#include "input_mapper.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int fail_new, fail_init, fail_enable, fail_write;
static int new_calls, init_calls, enable_calls, disable_calls, delete_calls, write_calls;
static int fake_channel;
static i2s_std_config_t captured;
static uint8_t written_data[64];
static size_t written_size;

esp_err_t i2s_new_channel(const i2s_chan_config_t *cfg, i2s_chan_handle_t *tx, i2s_chan_handle_t *rx)
{
    assert(cfg && cfg->role == I2S_ROLE_MASTER && tx && !rx);
    ++new_calls;
    if (fail_new) return ESP_ERR_NO_MEM;
    *tx = &fake_channel;
    return ESP_OK;
}
esp_err_t i2s_channel_init_std_mode(i2s_chan_handle_t ch, const i2s_std_config_t *cfg)
{
    assert(ch == &fake_channel); captured = *cfg; ++init_calls;
    return fail_init ? ESP_ERR_INVALID_STATE : ESP_OK;
}
esp_err_t i2s_channel_enable(i2s_chan_handle_t ch)
{
    assert(ch == &fake_channel); ++enable_calls;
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
    ++write_calls;
    if (fail_write) return ESP_ERR_INVALID_STATE;
    assert(size <= sizeof(written_data));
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
    c = config();
    fail_init = 1;
    assert(rh_max98357_init(&audio, &c) == ESP_ERR_INVALID_STATE);
    assert(delete_calls == 1);
    fail_init = 0; fail_enable = 1;
    assert(rh_max98357_init(&audio, &c) == ESP_ERR_INVALID_STATE);
    assert(delete_calls == 2);
    fail_enable = 0;
    assert(rh_max98357_init(&audio, &c) == ESP_OK);
    assert(audio.initialized && rh_max98357_get_volume(&audio) == 100);
    assert(captured.clk_cfg.sample_rate_hz == 44100);
    assert(captured.slot_cfg.slot_mode == I2S_SLOT_MODE_STEREO);
    assert(captured.gpio_cfg.bclk == 4 && captured.gpio_cfg.ws == 5 && captured.gpio_cfg.dout == 6);
    assert(rh_max98357_init(&audio, &c) == ESP_ERR_INVALID_STATE);
    assert(rh_max98357_deinit(&audio) == ESP_OK);
    assert(disable_calls == 1 && delete_calls == 3 && !audio.initialized);
}

static void test_volume_and_pcm_write(void)
{
    rh_max98357_t audio = RH_MAX98357_INITIALIZER;
    rh_max98357_config_t c = config();
    assert(rh_max98357_init(&audio, &c) == ESP_OK);
    assert(rh_max98357_set_volume(&audio, 101) == ESP_ERR_INVALID_ARG);
    assert(rh_max98357_handle_volume_buttons(&audio, RH_BUTTON_VOLUME_UP) == ESP_OK);
    assert(rh_max98357_get_volume(&audio) == 100);
    assert(rh_max98357_set_volume(&audio, 50) == ESP_OK);
    assert(rh_max98357_handle_volume_buttons(&audio, RH_BUTTON_VOLUME_UP) == ESP_OK);
    assert(rh_max98357_get_volume(&audio) == 55);
    assert(rh_max98357_handle_volume_buttons(&audio, RH_BUTTON_VOLUME_DOWN) == ESP_OK);
    assert(rh_max98357_get_volume(&audio) == 50);
    assert(rh_max98357_adjust_volume(&audio, -1000) == ESP_OK);
    assert(rh_max98357_get_volume(&audio) == 0);
    assert(rh_max98357_adjust_volume(&audio, 1000) == ESP_OK);
    assert(rh_max98357_get_volume(&audio) == 100);

    const int16_t pcm[] = {1000, -1000, 32767, -32768};
    size_t bytes = 0;
    assert(rh_max98357_set_volume(&audio, 50) == ESP_OK);
    assert(rh_max98357_write(&audio, pcm, sizeof(pcm), &bytes) == ESP_OK);
    assert(bytes == sizeof(pcm) && written_size == sizeof(pcm));
    const int16_t *scaled = (const int16_t *)written_data;
    assert(scaled[0] == 500 && scaled[1] == -500);
    assert(scaled[2] == 16383 && scaled[3] == -16384);
    assert(rh_max98357_write(&audio, pcm, 3, &bytes) == ESP_ERR_INVALID_SIZE);
    assert(bytes == 0);
    assert(rh_max98357_deinit(&audio) == ESP_OK);
}

static void test_24_bit_volume_is_explicitly_unsupported(void)
{
    rh_max98357_t audio = RH_MAX98357_INITIALIZER;
    rh_max98357_config_t c = config();
    c.bits_per_sample = I2S_DATA_BIT_WIDTH_24BIT;
    assert(rh_max98357_init(&audio, &c) == ESP_OK);
    const uint8_t pcm[6] = {0};
    assert(rh_max98357_set_volume(&audio, 75) == ESP_OK);
    assert(rh_max98357_write(&audio, pcm, sizeof(pcm), NULL) == ESP_ERR_NOT_SUPPORTED);
    assert(rh_max98357_deinit(&audio) == ESP_OK);
}

int main(void)
{
    test_validation_and_init_cleanup();
    test_volume_and_pcm_write();
    test_24_bit_volume_is_explicitly_unsupported();
    puts("MAX98357 ESP-IDF I2S adapter host tests passed");
    return 0;
}
