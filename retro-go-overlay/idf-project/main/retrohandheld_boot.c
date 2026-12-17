#include "shared.h"
#include "retrohandheld_core_dispatch.h"
#include "usb_gamepad_tinyusb.h"
#include "esp_log.h"

/* The launcher entry is renamed by the overlay script and reuses the
 * rg_system_init() instance created here via rg_system_reinit(). */
extern void rh_retro_go_launcher_app_main(void);
extern void rh_gba_app_main(void);

void rh_retrohandheld_boot(void)
{
    rg_app_t *app = rg_system_init(AUDIO_SAMPLE_RATE, NULL, NULL);
    /* Do not dereference the application context if storage/config startup
     * failed. Panic with a useful reason rather than jumping into a core with
     * an invalid Retro-Go system state. */
    if (!app)
        RG_PANIC("Retro-Go system initialization failed");

    /* Start native USB-OTG HID gamepad after Retro-Go has initialized the
     * shared button/joystick adapter. The console continues running locally. */
    const esp_err_t usb_result = rh_usb_gamepad_tinyusb_start();
    if (usb_result == ESP_OK)
        ESP_LOGI("retrohandheld", "Native USB HID gamepad ready on built-in USB port");
    else
        ESP_LOGW("retrohandheld", "USB gamepad unavailable: %s", esp_err_to_name(usb_result));

    const char *ns = app->configNs ? app->configNs : "";
    const rh_core_id_t core = rh_core_from_namespace(ns);

    RG_LOGI("RetroHandheld boot dispatcher: namespace=%s core=%d", ns, (int)core);
    switch (core)
    {
    case RH_CORE_GBC:  gbc_main(); break;
    case RH_CORE_NES:  nes_main(); break;
    case RH_CORE_PCE:  pce_main(); break;
    case RH_CORE_SMS:  sms_main(); break;
    case RH_CORE_GW:   gw_main(); break;
    case RH_CORE_SNES: snes_main(); break;
    case RH_CORE_GBA:  rh_gba_app_main(); break;
    case RH_CORE_LYNX: lynx_main(); break;
    case RH_CORE_LAUNCHER:
    default:           rh_retro_go_launcher_app_main(); break;
    }

    RG_PANIC("RetroHandheld application returned unexpectedly");
}
