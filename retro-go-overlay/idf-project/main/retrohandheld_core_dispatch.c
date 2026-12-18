#include "retrohandheld_core_dispatch.h"
#include <string.h>

rh_core_id_t rh_core_from_namespace(const char *name)
{
    if (!name || !name[0]) return RH_CORE_LAUNCHER;
    if (!strcmp(name, "gb") || !strcmp(name, "gbc")) return RH_CORE_GBC;
    if (!strcmp(name, "nes")) return RH_CORE_NES;
    if (!strcmp(name, "pce")) return RH_CORE_PCE;
    if (!strcmp(name, "sms") || !strcmp(name, "gg") || !strcmp(name, "col")) return RH_CORE_SMS;
    if (!strcmp(name, "gw")) return RH_CORE_GW;
    if (!strcmp(name, "snes")) return RH_CORE_SNES;
    if (!strcmp(name, "lnx")) return RH_CORE_LYNX;
    if (!strcmp(name, "gba")) return RH_CORE_GBA;
    if (!strcmp(name, "ngp") || !strcmp(name, "ngc")) return RH_CORE_NGP;
    if (!strcmp(name, "ws") || !strcmp(name, "wsc")) return RH_CORE_WONDERSWAN;
    if (!strcmp(name, "md") || !strcmp(name, "gen") || !strcmp(name, "bin")) return RH_CORE_GENESIS;
    if (!strcmp(name, "msx")) return RH_CORE_MSX;
    return RH_CORE_LAUNCHER;
}
