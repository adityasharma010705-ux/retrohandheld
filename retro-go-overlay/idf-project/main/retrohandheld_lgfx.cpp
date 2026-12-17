#include "retrohandheld_lgfx.h"

#include <LovyanGFX.hpp>
#include <driver/spi_master.h>
#include <esp_log.h>

#include "../../target/retrohandheld/config.h"

static const char *TAG = "rh_lgfx";

class RetroHandheldPanel : public lgfx::Panel_ILI9488 {
protected:
    const uint8_t *getInitCommands(uint8_t listno) const override
    {
        /* Keep the known-working ILI9488 power/gamma sequence from the
         * previous RetroHandheld driver. LovyanGFX owns SPI, RGB565->RGB666
         * conversion, DMA and address-window handling. */
        static constexpr uint8_t init_commands[] = {
            0x01, 0x80, 150, /* software reset + delay */
            0xE0, 15, 0x00, 0x03, 0x09, 0x08, 0x16, 0x0A, 0x3F, 0x78, 0x4C, 0x09, 0x0A, 0x08, 0x16, 0x1A, 0x0F,
            0xE1, 15, 0x00, 0x16, 0x19, 0x03, 0x0F, 0x05, 0x32, 0x45, 0x46, 0x04, 0x0E, 0x0D, 0x35, 0x37, 0x0F,
            0xC0, 2, 0x17, 0x15,
            0xC1, 1, 0x41,
            0xC5, 3, 0x00, 0x12, 0x80,
            0xB0, 1, 0x00,
            0xB1, 1, 0xA0,
            0xB4, 1, 0x02,
            0xB6, 3, 0x02, 0x02, 0x3B,
            0xB7, 1, 0xC6,
            0xF7, 4, 0xA9, 0x51, 0x2C, 0x82,
            0x11, 0x80, 120, /* sleep out + delay */
            0x13, 0,         /* normal display mode */
            0x29, 0x80, 25,  /* display on + delay */
            0xFF, 0xFF
        };
        return listno == 0 ? init_commands : nullptr;
    }
};

class RetroHandheldLGFX : public lgfx::LGFX_Device {
public:
    RetroHandheldLGFX()
    {
        auto bus_cfg = bus_.config();
        bus_cfg.spi_host = SPI2_HOST;
        bus_cfg.spi_mode = 0;
        bus_cfg.freq_write = RG_SCREEN_SPEED;
        bus_cfg.freq_read = 10000000;
        bus_cfg.spi_3wire = false;
        bus_cfg.use_lock = true;
        bus_cfg.dma_channel = SPI_DMA_CH_AUTO;
        bus_cfg.pin_sclk = RG_GPIO_LCD_CLK;
        bus_cfg.pin_mosi = RG_GPIO_LCD_MOSI;
        bus_cfg.pin_miso = -1;
        bus_cfg.pin_dc = RG_GPIO_LCD_DC;
        bus_.config(bus_cfg);

        auto panel_cfg = panel_.config();
        panel_cfg.pin_cs = RG_GPIO_LCD_CS;
        panel_cfg.pin_rst = RG_GPIO_LCD_RST;
        panel_cfg.pin_busy = -1;
        panel_cfg.panel_width = 320;
        panel_cfg.panel_height = 480;
        panel_cfg.offset_x = 0;
        panel_cfg.offset_y = 0;
        panel_cfg.offset_rotation = 0;
        panel_cfg.readable = false;
        panel_cfg.bus_shared = false;
        panel_.config(panel_cfg);
        panel_.setBus(&bus_);
        setPanel(&panel_);
    }

private:
    lgfx::Bus_SPI bus_;
    RetroHandheldPanel panel_;
};

static RetroHandheldLGFX display;
static bool display_ready = false;
static bool window_open = false;

extern "C" esp_err_t rh_lgfx_init(void)
{
    if (display_ready) return ESP_OK;

    if (!display.begin()) {
        ESP_LOGE(TAG, "LovyanGFX panel initialization failed");
        return ESP_FAIL;
    }

    /* Rotation 1 maps the panel's native 320x480 memory to 480x320 landscape.
     * ILI9488 SPI is always transmitted as 18-bit RGB666 by LovyanGFX. */
    display.setColorDepth(16);
    display.setRotation(1);
    display_ready = true;
    ESP_LOGI(TAG, "LovyanGFX ready: ILI9488 480x320 SPI at %d Hz", RG_SCREEN_SPEED);
    return ESP_OK;
}

extern "C" void rh_lgfx_deinit(void)
{
    if (window_open) {
        display.waitDMA();
        display.endWrite();
        window_open = false;
    }
    display_ready = false;
}

extern "C" esp_err_t rh_lgfx_set_window(int left, int top, int width, int height)
{
    if (!display_ready || left < 0 || top < 0 ||
        width <= 0 || height <= 0 ||
        left >= RG_SCREEN_WIDTH || top >= RG_SCREEN_HEIGHT ||
        width > RG_SCREEN_WIDTH - left || height > RG_SCREEN_HEIGHT - top) {
        return ESP_ERR_INVALID_ARG;
    }

    /* Retro-Go may split one rectangle into several line-buffer chunks.
     * Close the previous rectangle only when the next address window begins. */
    if (window_open) {
        display.waitDMA();
        display.endWrite();
        window_open = false;
    }

    display.startWrite();
    display.setAddrWindow(left, top, width, height);
    window_open = true;
    return ESP_OK;
}

extern "C" esp_err_t rh_lgfx_write_pixels(const uint16_t *pixels, size_t count)
{
    if (!display_ready || !window_open || !pixels || count == 0 ||
        count > (size_t)(RG_SCREEN_WIDTH * 12)) {
        if (window_open) {
            display.endWrite();
            window_open = false;
        }
        return ESP_ERR_INVALID_ARG;
    }

    /* The source is Retro-Go's aligned internal DMA line buffer. LovyanGFX
     * converts RGB565 to the ILI9488's 3-byte RGB666 wire format. */
    display.writePixelsDMA(pixels, (int32_t)count, false);
    /* The caller reuses its line buffer immediately after this function.
     * Wait for DMA, but keep the address window and bus transaction open so
     * the next chunk continues at the correct pixel in the same rectangle. */
    display.waitDMA();
    return ESP_OK;
}

extern "C" void rh_lgfx_sync(void)
{
    if (window_open) {
        display.waitDMA();
        display.endWrite();
        window_open = false;
    }
}
