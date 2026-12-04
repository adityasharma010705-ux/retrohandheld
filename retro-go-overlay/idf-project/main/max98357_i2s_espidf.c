#include "max98357_i2s_espidf.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "input_mapper.h"

static int valid_config(const rh_max98357_config_t *config)
{
    if (!config) return 0;
    if (config->port != I2S_NUM_0 && config->port != I2S_NUM_1) return 0;
    if (config->bclk_gpio < 0 || config->bclk_gpio >= GPIO_NUM_MAX ||
        config->ws_gpio < 0 || config->ws_gpio >= GPIO_NUM_MAX ||
        config->data_gpio < 0 || config->data_gpio >= GPIO_NUM_MAX) return 0;
    if (config->bclk_gpio == config->ws_gpio ||
        config->bclk_gpio == config->data_gpio ||
        config->ws_gpio == config->data_gpio) return 0;
    if (config->sample_rate_hz < 8000 || config->sample_rate_hz > 96000) return 0;
    if (config->bits_per_sample != I2S_DATA_BIT_WIDTH_16BIT &&
        config->bits_per_sample != I2S_DATA_BIT_WIDTH_24BIT &&
        config->bits_per_sample != I2S_DATA_BIT_WIDTH_32BIT) return 0;
    return 1;
}

esp_err_t rh_max98357_init(rh_max98357_t *audio, const rh_max98357_config_t *config)
{
    if (!audio || !valid_config(config)) return ESP_ERR_INVALID_ARG;
    if (audio->initialized) return ESP_ERR_INVALID_STATE;
    memset(audio, 0, sizeof(*audio));
    audio->volume_percent = 100;
    audio->bits_per_sample = config->bits_per_sample;
    i2s_chan_config_t channel_config = I2S_CHANNEL_DEFAULT_CONFIG(config->port, I2S_ROLE_MASTER);
    esp_err_t err = i2s_new_channel(&channel_config, &audio->tx_channel, NULL);
    if (err != ESP_OK) return err;
    i2s_std_config_t standard_config = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(config->sample_rate_hz),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(config->bits_per_sample,
            config->stereo ? I2S_SLOT_MODE_STEREO : I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED, .bclk = config->bclk_gpio,
            .ws = config->ws_gpio, .dout = config->data_gpio, .din = I2S_GPIO_UNUSED,
            .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false},
        },
    };
    if (config->bits_per_sample == I2S_DATA_BIT_WIDTH_24BIT)
        standard_config.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_384;
    err = i2s_channel_init_std_mode(audio->tx_channel, &standard_config);
    if (err != ESP_OK) { (void)i2s_del_channel(audio->tx_channel); audio->tx_channel = NULL; return err; }
    err = i2s_channel_enable(audio->tx_channel);
    if (err != ESP_OK) { (void)i2s_del_channel(audio->tx_channel); audio->tx_channel = NULL; return err; }
    audio->initialized = 1;
    return ESP_OK;
}

esp_err_t rh_max98357_set_volume(rh_max98357_t *audio, unsigned percent)
{
    if (!audio || !audio->initialized) return ESP_ERR_INVALID_STATE;
    if (percent > 100) return ESP_ERR_INVALID_ARG;
    audio->volume_percent = (uint8_t)percent;
    return ESP_OK;
}

unsigned rh_max98357_get_volume(const rh_max98357_t *audio)
{
    return (audio && audio->initialized) ? audio->volume_percent : 0;
}

esp_err_t rh_max98357_adjust_volume(rh_max98357_t *audio, int delta)
{
    if (!audio || !audio->initialized) return ESP_ERR_INVALID_STATE;
    int next = (int)audio->volume_percent + delta;
    if (next < 0) next = 0;
    if (next > 100) next = 100;
    audio->volume_percent = (uint8_t)next;
    return ESP_OK;
}

esp_err_t rh_max98357_handle_volume_buttons(rh_max98357_t *audio, uint32_t edges)
{
    if (!audio || !audio->initialized) return ESP_ERR_INVALID_STATE;
    int delta = 0;
    if (edges & RH_BUTTON_VOLUME_UP) delta += 5;
    if (edges & RH_BUTTON_VOLUME_DOWN) delta -= 5;
    return delta ? rh_max98357_adjust_volume(audio, delta) : ESP_OK;
}

esp_err_t rh_max98357_write(rh_max98357_t *audio, const void *pcm_data,
                            size_t byte_count, size_t *bytes_written)
{
    if (bytes_written) *bytes_written = 0;
    if (!audio || !audio->initialized || !pcm_data || byte_count == 0)
        return ESP_ERR_INVALID_ARG;
    const void *output = pcm_data;
    void *scaled = NULL;
    if (audio->volume_percent != 100) {
        /* ESP-IDF I2S 16-bit and 32-bit slots are signed native-endian PCM.
         * 24-bit packing varies by producer, so don't silently corrupt it. */
        if (audio->bits_per_sample == I2S_DATA_BIT_WIDTH_24BIT)
            return ESP_ERR_NOT_SUPPORTED;
        size_t sample_size = audio->bits_per_sample == I2S_DATA_BIT_WIDTH_16BIT ? 2u : 4u;
        if (byte_count % sample_size != 0) return ESP_ERR_INVALID_SIZE;
        scaled = malloc(byte_count);
        if (!scaled) return ESP_ERR_NO_MEM;
        if (sample_size == 2u) {
            const int16_t *src = (const int16_t *)pcm_data;
            int16_t *dst = (int16_t *)scaled;
            for (size_t i = 0; i < byte_count / 2u; ++i)
                dst[i] = (int16_t)(((int32_t)src[i] * audio->volume_percent) / 100);
        } else {
            const int32_t *src = (const int32_t *)pcm_data;
            int32_t *dst = (int32_t *)scaled;
            for (size_t i = 0; i < byte_count / 4u; ++i)
                dst[i] = (int32_t)(((int64_t)src[i] * audio->volume_percent) / 100);
        }
        output = scaled;
    }
    size_t written = 0;
    esp_err_t err = i2s_channel_write(audio->tx_channel, output, byte_count, &written, 1000);
    free(scaled);
    if (bytes_written) *bytes_written = written;
    return err;
}

esp_err_t rh_max98357_deinit(rh_max98357_t *audio)
{
    if (!audio) return ESP_ERR_INVALID_ARG;
    if (!audio->initialized) return ESP_ERR_INVALID_STATE;
    esp_err_t err = i2s_channel_disable(audio->tx_channel);
    if (err != ESP_OK) return err;
    err = i2s_del_channel(audio->tx_channel);
    if (err != ESP_OK) return err;
    audio->tx_channel = NULL;
    audio->initialized = 0;
    audio->volume_percent = 0;
    return ESP_OK;
}
