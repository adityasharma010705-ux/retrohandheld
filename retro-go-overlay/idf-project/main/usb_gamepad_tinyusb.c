#include "usb_gamepad_tinyusb.h"

#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "tinyusb.h"
#include "tinyusb_default_config.h"
#include "class/hid/hid_device.h"

#include "usb_gamepad_input.h"
#include "usb_gamepad_report.h"

#define RH_USB_HID_EP_IN 0x81
#define RH_USB_HID_EP_SIZE 16
#define RH_USB_HID_POLL_INTERVAL_MS 1
#define RH_USB_REPORT_INTERVAL_MS 8

#define RH_USB_CONFIG_DESC_LEN (TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN)

static const char *s_usb_strings[] = {
    (const char[]){0x09, 0x04},
    "RetroHandheld",
    "RetroHandheld USB Gamepad",
    "RH-S3-GAMEPAD",
    "Gamepad Interface"
};

static const uint8_t s_usb_configuration_descriptor[] = {
    TUD_CONFIG_DESCRIPTOR(1, 1, 0, RH_USB_CONFIG_DESC_LEN,
                          TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP, 100),
    TUD_HID_DESCRIPTOR(0, 4, false,
                       sizeof(rh_usb_gamepad_report_descriptor),
                       RH_USB_HID_EP_IN, RH_USB_HID_EP_SIZE,
                       RH_USB_HID_POLL_INTERVAL_MS)
};

static bool s_driver_installed;

uint8_t const *tud_hid_descriptor_report_cb(uint8_t instance)
{
    (void)instance;
    return rh_usb_gamepad_report_descriptor;
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id,
                               hid_report_type_t report_type,
                               uint8_t *buffer, uint16_t requested_length)
{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)requested_length;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                           hid_report_type_t report_type,
                           uint8_t const *buffer, uint16_t buffer_size)
{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)buffer_size;
}

static void gamepad_report_task(void *arg)
{
    (void)arg;
    uint8_t report[RH_USB_GAMEPAD_REPORT_SIZE];

    for (;;) {
        if (tud_mounted() && !tud_suspended() && tud_hid_n_ready(0)) {
            if (rh_usb_gamepad_read_report(report) == 0) {
                (void)tud_hid_n_report(0, 0, report, sizeof(report));
            }
        }
        vTaskDelay(pdMS_TO_TICKS(RH_USB_REPORT_INTERVAL_MS));
    }
}

esp_err_t rh_usb_gamepad_tinyusb_start(void)
{
    if (s_driver_installed)
        return ESP_ERR_INVALID_STATE;

    tinyusb_config_t config = TINYUSB_DEFAULT_CONFIG();
    config.descriptor.device = NULL;
    config.descriptor.full_speed_config = s_usb_configuration_descriptor;
    config.descriptor.string = s_usb_strings;
    config.descriptor.string_count =
        sizeof(s_usb_strings) / sizeof(s_usb_strings[0]);

    esp_err_t result = tinyusb_driver_install(&config);
    if (result != ESP_OK)
        return result;

    s_driver_installed = true;
    if (xTaskCreate(gamepad_report_task, "rh_usb_gamepad", 4096, NULL,
                    5, NULL) != pdPASS) {
        /* Driver remains installed; report task can be retried after reboot. */
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
