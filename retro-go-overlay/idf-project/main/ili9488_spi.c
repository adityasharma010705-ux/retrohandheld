#include "ili9488_spi.h"
#include <string.h>

static int send(rh_ili9488_t *display, uint8_t command, const uint8_t *data, size_t length)
{
    if (display->transport.write_command(display->transport.context, command, data, length) != 0)
        return RH_ILI9488_ERR_IO;
    return RH_ILI9488_OK;
}

static int delay_ms(rh_ili9488_t *display, uint32_t milliseconds)
{
    if (display->transport.delay_ms(display->transport.context, milliseconds) != 0)
        return RH_ILI9488_ERR_IO;
    return RH_ILI9488_OK;
}

int rh_ili9488_init(rh_ili9488_t *display, const rh_ili9488_transport_t *transport,
                    uint16_t width, uint16_t height, uint8_t madctl)
{
    if (!display || !transport || !transport->write_command || !transport->delay_ms ||
        !transport->write_pixels || width == 0 || height == 0)
        return RH_ILI9488_ERR_ARGUMENT;

    memset(display, 0, sizeof(*display));
    display->transport = *transport;
    display->width = width;
    display->height = height;
    display->madctl = madctl;

    /* Panel power/gamma setup follows the established ILI9488 SPI sequence
       used by TFT_eSPI. Keep the panel in 18-bit RGB666 mode for 3-wire-byte
       pixel transfers; MADCTL is target-configurable for rotation/BGR order. */
    if (send(display, 0x01, NULL, 0) != RH_ILI9488_OK ||
        delay_ms(display, 150) != RH_ILI9488_OK)
        return RH_ILI9488_ERR_IO;

    static const uint8_t positive_gamma[15] = {
        0x00, 0x03, 0x09, 0x08, 0x16, 0x0A, 0x3F, 0x78,
        0x4C, 0x09, 0x0A, 0x08, 0x16, 0x1A, 0x0F
    };
    static const uint8_t negative_gamma[15] = {
        0x00, 0x16, 0x19, 0x03, 0x0F, 0x05, 0x32, 0x45,
        0x46, 0x04, 0x0E, 0x0D, 0x35, 0x37, 0x0F
    };
    static const uint8_t power_control_1[2] = {0x17, 0x15};
    static const uint8_t power_control_2 = 0x41;
    static const uint8_t vcom_control[3] = {0x00, 0x12, 0x80};
    static const uint8_t interface_mode = 0x00;
    static const uint8_t frame_rate = 0xA0;
    static const uint8_t inversion_control = 0x02;
    static const uint8_t display_function[3] = {0x02, 0x02, 0x3B};
    static const uint8_t entry_mode = 0xC6;
    static const uint8_t adjust_control[4] = {0xA9, 0x51, 0x2C, 0x82};
    const uint8_t pixel_format = 0x66; /* 18-bit RGB666 over serial SPI */

    if (send(display, 0xE0, positive_gamma, sizeof(positive_gamma)) != RH_ILI9488_OK ||
        send(display, 0xE1, negative_gamma, sizeof(negative_gamma)) != RH_ILI9488_OK ||
        send(display, 0xC0, power_control_1, sizeof(power_control_1)) != RH_ILI9488_OK ||
        send(display, 0xC1, &power_control_2, 1) != RH_ILI9488_OK ||
        send(display, 0xC5, vcom_control, sizeof(vcom_control)) != RH_ILI9488_OK ||
        send(display, 0x36, &display->madctl, 1) != RH_ILI9488_OK ||
        send(display, 0x3A, &pixel_format, 1) != RH_ILI9488_OK ||
        send(display, 0xB0, &interface_mode, 1) != RH_ILI9488_OK ||
        send(display, 0xB1, &frame_rate, 1) != RH_ILI9488_OK ||
        send(display, 0xB4, &inversion_control, 1) != RH_ILI9488_OK ||
        send(display, 0xB6, display_function, sizeof(display_function)) != RH_ILI9488_OK ||
        send(display, 0xB7, &entry_mode, 1) != RH_ILI9488_OK ||
        send(display, 0xF7, adjust_control, sizeof(adjust_control)) != RH_ILI9488_OK ||
        send(display, 0x11, NULL, 0) != RH_ILI9488_OK ||
        delay_ms(display, 120) != RH_ILI9488_OK ||
        send(display, 0x29, NULL, 0) != RH_ILI9488_OK ||
        delay_ms(display, 25) != RH_ILI9488_OK)
        return RH_ILI9488_ERR_IO;

    display->initialized = true;
    return RH_ILI9488_OK;
}

int rh_ili9488_set_inversion(rh_ili9488_t *display, bool enabled)
{
    if (!display || !display->initialized)
        return RH_ILI9488_ERR_STATE;
    return send(display, enabled ? 0x21 : 0x20, NULL, 0);
}

int rh_ili9488_set_window(rh_ili9488_t *display, uint16_t x, uint16_t y,
                          uint16_t width, uint16_t height)
{
    if (!display || !display->initialized)
        return RH_ILI9488_ERR_STATE;
    if (width == 0 || height == 0 || x >= display->width || y >= display->height ||
        width > (uint16_t)(display->width - x) || height > (uint16_t)(display->height - y))
        return RH_ILI9488_ERR_ARGUMENT;

    const uint16_t x_end = (uint16_t)(x + width - 1);
    const uint16_t y_end = (uint16_t)(y + height - 1);
    const uint8_t column_data[4] = {
        (uint8_t)(x >> 8), (uint8_t)x, (uint8_t)(x_end >> 8), (uint8_t)x_end
    };
    const uint8_t row_data[4] = {
        (uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(y_end >> 8), (uint8_t)y_end
    };

    display->active_window_pixels = 0;
    if (send(display, 0x2A, column_data, sizeof(column_data)) != RH_ILI9488_OK ||
        send(display, 0x2B, row_data, sizeof(row_data)) != RH_ILI9488_OK ||
        send(display, 0x2C, NULL, 0) != RH_ILI9488_OK)
        return RH_ILI9488_ERR_IO;

    display->active_window_pixels = (uint32_t)width * (uint32_t)height;
    return RH_ILI9488_OK;
}

int rh_ili9488_write_pixels(rh_ili9488_t *display, const uint16_t *pixels, size_t count)
{
    if (!display || !display->initialized)
        return RH_ILI9488_ERR_STATE;
    if (!pixels || count == 0 || display->active_window_pixels == 0 ||
        count > display->active_window_pixels)
        return RH_ILI9488_ERR_ARGUMENT;
    if (display->transport.write_pixels(display->transport.context, pixels, count) != 0)
        return RH_ILI9488_ERR_IO;
    display->active_window_pixels -= (uint32_t)count;
    return RH_ILI9488_OK;
}

void rh_ili9488_rgb565_be_to_rgb666(const uint8_t *source, uint8_t *destination, size_t count)
{
    if (!source || !destination)
        return;

    for (size_t i = 0; i < count; ++i) {
        /* Retro-Go swaps each RGB565 word before passing its byte stream here. */
        const uint16_t pixel = (uint16_t)(((uint16_t)source[i * 2] << 8) | source[i * 2 + 1]);
        /* Expand RGB565 directly into the top six bits of each RGB666 byte.
           This is bit-for-bit equivalent to 5->6-bit replication, with fewer
           intermediate values in the per-pixel hot loop. */
        destination[i * 3] = (uint8_t)(((pixel >> 8) & 0xF8) |
                                       ((pixel >> 13) & 0x04));
        destination[i * 3 + 1] = (uint8_t)((pixel >> 3) & 0xFC);
        destination[i * 3 + 2] = (uint8_t)(((pixel << 3) & 0xF8) |
                                           ((pixel >> 2) & 0x04));
    }
}
