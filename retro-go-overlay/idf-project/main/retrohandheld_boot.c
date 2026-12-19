#include "shared.h"
#include "retrohandheld_core_dispatch.h"
#include "esp_log.h"

/* These frontends are compiled into the same image by CMake. Their app_main
 * symbols are renamed there so each can be selected by the boot dispatcher. */
extern void rh_retro_go_launcher_app_main(void);
extern void rh_gba_app_main(void);
extern void rh_gwenesis_app_main(void);
extern void rh_fmsx_app_main(void);
extern void rh_ngp_app_main(void);
extern void rh_oswan_app_main(void);

void rh_retrohandheld_boot(void)
{
    rg_app_t *app = rg_system_init(AUDIO_SAMPLE_RATE, NULL, NULL);
    /* Do not dereference the application context if storage/config startup
     * failed. Panic with a useful reason rather than jumping into a core with
     * an invalid Retro-Go system state. */
    if (!app)
        RG_PANIC("Retro-Go system initialization failed");

    /* USB HID gamepad intentionally disabled: this handheld uses its
     * on-device controls only. Avoid starting the background TinyUSB task. */
    const char *ns = app->configNs ? app->configNs : "";
    const rh_core_id_t core = rh_core_from_namespace(ns);

    RG_LOGI("RetroHandheld boot dispatcher: namespace=%s core=%d", ns, (int)core);
    switch (core)
    {
    case RH_CORE_GBC:         gbc_main(); break;
    case RH_CORE_NES:         nes_main(); break;
    case RH_CORE_PCE:         pce_main(); break;
    case RH_CORE_SMS:         sms_main(); break;
    case RH_CORE_GW:          gw_main(); break;
    case RH_CORE_SNES:        snes_main(); break;
    case RH_CORE_GBA:         rh_gba_app_main(); break;
    case RH_CORE_LYNX:        lynx_main(); break;
    case RH_CORE_MEGA_DRIVE:  rh_gwenesis_app_main(); break;
    case RH_CORE_MSX:         rh_fmsx_app_main(); break;
    case RH_CORE_NGP:         rh_ngp_app_main(); break;
    case RH_CORE_WONDERSWAN:  rh_oswan_app_main(); break;
    case RH_CORE_LAUNCHER:
    default:                  rh_retro_go_launcher_app_main(); break;
    }

    RG_PANIC("RetroHandheld application returned unexpectedly");
}
