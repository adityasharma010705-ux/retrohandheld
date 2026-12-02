#include "shared.h"
#include <string.h>

/* The launcher entry is renamed by the overlay script and reuses the
 * rg_system_init() instance created here via rg_system_reinit(). */
extern void rh_retro_go_launcher_app_main(void);

void rh_retrohandheld_boot(void)
{
    rg_app_t *app = rg_system_init(AUDIO_SAMPLE_RATE, NULL, NULL);
    const char *ns = app->configNs ? app->configNs : "";

    RG_LOGI("RetroHandheld boot dispatcher: namespace=%s", ns);
    if (strcmp(ns, "gb") == 0 || strcmp(ns, "gbc") == 0)
        gbc_main();
    else if (strcmp(ns, "nes") == 0)
        nes_main();
    else if (strcmp(ns, "pce") == 0)
        pce_main();
    else if (strcmp(ns, "sms") == 0 || strcmp(ns, "gg") == 0 || strcmp(ns, "col") == 0)
        sms_main();
    else if (strcmp(ns, "gw") == 0)
        gw_main();
    else if (strcmp(ns, "snes") == 0)
        snes_main();
#ifndef __TINYC__
    else if (strcmp(ns, "lnx") == 0)
        lynx_main();
#endif
    else
        rh_retro_go_launcher_app_main();

    RG_PANIC("RetroHandheld application returned unexpectedly");
}
