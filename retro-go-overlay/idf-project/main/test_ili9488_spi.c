#include "ili9488_spi.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t command;
    uint8_t data[16];
    size_t length;
} mock_command_t;

typedef struct {
    mock_command_t commands[24];
    size_t command_count;
    uint32_t delays[8];
    size_t delay_count;
    size_t pixel_count;
    uint16_t first_pixels[3];
    int fail_command;
} mock_transport_t;

static int mock_write_command(void *context, uint8_t command, const uint8_t *data, size_t length)
{
    mock_transport_t *mock = context;
    if (mock->fail_command == command)
        return -1;
    assert(mock->command_count < 24);
    assert(length <= 16);
    mock_command_t *record = &mock->commands[mock->command_count++];
    record->command = command;
    record->length = length;
    if (length)
        memcpy(record->data, data, length);
    return 0;
}

static int mock_delay(void *context, uint32_t milliseconds)
{
    mock_transport_t *mock = context;
    assert(mock->delay_count < 8);
    mock->delays[mock->delay_count++] = milliseconds;
    return 0;
}

static int mock_pixels(void *context, const uint16_t *pixels, size_t count)
{
    mock_transport_t *mock = context;
    mock->pixel_count = count;
    if (count >= 3)
        memcpy(mock->first_pixels, pixels, sizeof(mock->first_pixels));
    return 0;
}

static rh_ili9488_transport_t make_transport(mock_transport_t *mock)
{
    rh_ili9488_transport_t transport = {
        .context = mock,
        .write_command = mock_write_command,
        .delay_ms = mock_delay,
        .write_pixels = mock_pixels
    };
    return transport;
}

static void test_init_and_window(void)
{
    mock_transport_t mock = {0};
    rh_ili9488_transport_t transport = make_transport(&mock);
    rh_ili9488_t display;
    assert(rh_ili9488_init(&display, &transport, 480, 320, 0x08) == RH_ILI9488_OK);
    assert(display.initialized);
    assert(mock.command_count == 16);
    assert(mock.commands[0].command == 0x01);
    assert(mock.commands[1].command == 0xE0 && mock.commands[1].length == 15);
    assert(mock.commands[2].command == 0xE1 && mock.commands[2].length == 15);
    assert(mock.commands[3].command == 0xC0 && mock.commands[3].length == 2);
    assert(mock.commands[4].command == 0xC1 && mock.commands[4].data[0] == 0x41);
    assert(mock.commands[5].command == 0xC5 && mock.commands[5].length == 3);
    assert(mock.commands[6].command == 0x36 && mock.commands[6].data[0] == 0x08);
    assert(mock.commands[7].command == 0x3A && mock.commands[7].data[0] == 0x66);
    assert(mock.commands[8].command == 0xB0);
    assert(mock.commands[9].command == 0xB1);
    assert(mock.commands[10].command == 0xB4);
    assert(mock.commands[11].command == 0xB6 && mock.commands[11].length == 3);
    assert(mock.commands[12].command == 0xB7);
    assert(mock.commands[13].command == 0xF7 && mock.commands[13].length == 4);
    assert(mock.commands[14].command == 0x11);
    assert(mock.commands[15].command == 0x29);
    assert(mock.delay_count == 3 && mock.delays[0] == 150 &&
           mock.delays[1] == 120 && mock.delays[2] == 25);

    assert(rh_ili9488_set_inversion(&display, true) == RH_ILI9488_OK);
    assert(mock.commands[16].command == 0x21);
    assert(rh_ili9488_set_inversion(&display, false) == RH_ILI9488_OK);
    assert(mock.commands[17].command == 0x20);

    assert(rh_ili9488_set_window(&display, 5, 10, 20, 30) == RH_ILI9488_OK);
    assert(mock.command_count == 21);
    assert(mock.commands[18].command == 0x2A);
    const uint8_t expected_columns[] = {0x00, 0x05, 0x00, 0x18};
    assert(memcmp(mock.commands[18].data, expected_columns, sizeof(expected_columns)) == 0);
    assert(mock.commands[19].command == 0x2B);
    const uint8_t expected_rows[] = {0x00, 0x0A, 0x00, 0x27};
    assert(memcmp(mock.commands[19].data, expected_rows, sizeof(expected_rows)) == 0);
    assert(mock.commands[20].command == 0x2C);

    uint16_t pixels[600];
    for (size_t i = 0; i < 600; ++i)
        pixels[i] = (uint16_t)i;
    assert(rh_ili9488_write_pixels(&display, pixels, 601) == RH_ILI9488_ERR_ARGUMENT);
    assert(rh_ili9488_write_pixels(&display, pixels, 200) == RH_ILI9488_OK);
    assert(display.active_window_pixels == 400);
    assert(mock.pixel_count == 200 && mock.first_pixels[0] == 0 && mock.first_pixels[1] == 1 && mock.first_pixels[2] == 2);
    assert(rh_ili9488_write_pixels(&display, pixels + 200, 400) == RH_ILI9488_OK);
    assert(display.active_window_pixels == 0 && mock.pixel_count == 400);
    assert(rh_ili9488_write_pixels(&display, pixels, 1) == RH_ILI9488_ERR_ARGUMENT);
    assert(rh_ili9488_set_window(&display, 479, 0, 2, 1) == RH_ILI9488_ERR_ARGUMENT);
    assert(rh_ili9488_set_window(&display, 0, 319, 1, 2) == RH_ILI9488_ERR_ARGUMENT);
}

static void test_rgb565_be_to_rgb666(void)
{
    /* Retro-Go's display code swaps each RGB565 word before this driver. */
    const uint8_t rgb565_be[] = {
        0x00, 0x00, /* black */
        0xF8, 0x00, /* red */
        0x07, 0xE0, /* green */
        0x00, 0x1F, /* blue */
        0xFF, 0xFF  /* white */
    };
    uint8_t rgb666[15] = {0};
    const uint8_t expected[] = {
        0x00, 0x00, 0x00,
        0xFC, 0x00, 0x00,
        0x00, 0xFC, 0x00,
        0x00, 0x00, 0xFC,
        0xFC, 0xFC, 0xFC
    };
    rh_ili9488_rgb565_be_to_rgb666(rgb565_be, rgb666, 5);
    assert(memcmp(rgb666, expected, sizeof(expected)) == 0);

    /* Exhaustively compare the optimized hot loop against the original
       channel-expansion definition for every possible RGB565 color. */
    uint8_t input[512];
    uint8_t output[768];
    for (unsigned base = 0; base < 65536; base += 256) {
        for (unsigned j = 0; j < 256; ++j) {
            const uint16_t pixel = (uint16_t)(base + j);
            input[j * 2] = (uint8_t)(pixel >> 8);
            input[j * 2 + 1] = (uint8_t)pixel;
        }
        rh_ili9488_rgb565_be_to_rgb666(input, output, 256);
        for (unsigned j = 0; j < 256; ++j) {
            const uint16_t pixel = (uint16_t)(base + j);
            const uint8_t red5 = (uint8_t)((pixel >> 11) & 0x1F);
            const uint8_t green6 = (uint8_t)((pixel >> 5) & 0x3F);
            const uint8_t blue5 = (uint8_t)(pixel & 0x1F);
            const uint8_t expected_red = (uint8_t)(((red5 << 1) | (red5 >> 4)) << 2);
            const uint8_t expected_green = (uint8_t)(green6 << 2);
            const uint8_t expected_blue = (uint8_t)(((blue5 << 1) | (blue5 >> 4)) << 2);
            assert(output[j * 3] == expected_red);
            assert(output[j * 3 + 1] == expected_green);
            assert(output[j * 3 + 2] == expected_blue);
        }
    }
}

static void test_error_paths(void)
{
    mock_transport_t mock = {0};
    rh_ili9488_transport_t transport = make_transport(&mock);
    rh_ili9488_t display;
    assert(rh_ili9488_init(NULL, &transport, 480, 320, 0) == RH_ILI9488_ERR_ARGUMENT);
    assert(rh_ili9488_init(&display, NULL, 480, 320, 0) == RH_ILI9488_ERR_ARGUMENT);
    assert(rh_ili9488_set_window(&display, 0, 0, 1, 1) == RH_ILI9488_ERR_STATE);

    mock.fail_command = 0x3A;
    assert(rh_ili9488_init(&display, &transport, 480, 320, 0) == RH_ILI9488_ERR_IO);
    assert(!display.initialized);
}

int main(void)
{
    test_init_and_window();
    test_rgb565_be_to_rgb666();
    test_error_paths();
    puts("ILI9488 protocol core tests passed");
    return 0;
}
