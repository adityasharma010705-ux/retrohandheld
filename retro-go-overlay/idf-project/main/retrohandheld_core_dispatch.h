#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RH_CORE_LAUNCHER = 0,
    RH_CORE_GBC,
    RH_CORE_NES,
    RH_CORE_PCE,
    RH_CORE_SMS,
    RH_CORE_GW,
    RH_CORE_SNES,
    RH_CORE_LYNX,
    RH_CORE_GBA,
    RH_CORE_MEGA_DRIVE,
    RH_CORE_MSX,
    RH_CORE_NGP,
    RH_CORE_WONDERSWAN,
} rh_core_id_t;

/* Maps Retro-Go's persisted BootName namespace to a core in this image.
 * Unknown names deliberately return LAUNCHER as a safe recovery path. */
rh_core_id_t rh_core_from_namespace(const char *name);

#ifdef __cplusplus
}
#endif
