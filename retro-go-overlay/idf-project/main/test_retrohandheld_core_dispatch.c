#include "retrohandheld_core_dispatch.h"
#include <assert.h>
#include <stddef.h>

int main(void)
{
    assert(rh_core_from_namespace(NULL) == RH_CORE_LAUNCHER);
    assert(rh_core_from_namespace("") == RH_CORE_LAUNCHER);
    assert(rh_core_from_namespace("launcher") == RH_CORE_LAUNCHER);
    assert(rh_core_from_namespace("unexpected") == RH_CORE_LAUNCHER);
    assert(rh_core_from_namespace("gb") == RH_CORE_GBC);
    assert(rh_core_from_namespace("gbc") == RH_CORE_GBC);
    assert(rh_core_from_namespace("nes") == RH_CORE_NES);
    assert(rh_core_from_namespace("pce") == RH_CORE_PCE);
    assert(rh_core_from_namespace("sms") == RH_CORE_SMS);
    assert(rh_core_from_namespace("gg") == RH_CORE_SMS);
    assert(rh_core_from_namespace("col") == RH_CORE_SMS);
    assert(rh_core_from_namespace("gw") == RH_CORE_GW);
    assert(rh_core_from_namespace("snes") == RH_CORE_SNES);
    assert(rh_core_from_namespace("lnx") == RH_CORE_LYNX);
    assert(rh_core_from_namespace("gba") == RH_CORE_GBA);
    assert(rh_core_from_namespace("md") == RH_CORE_MEGA_DRIVE);
    assert(rh_core_from_namespace("gen") == RH_CORE_MEGA_DRIVE);
    assert(rh_core_from_namespace("msx") == RH_CORE_MSX);
    assert(rh_core_from_namespace("ngp") == RH_CORE_NGP);
    assert(rh_core_from_namespace("ngc") == RH_CORE_NGP);
    assert(rh_core_from_namespace("ws") == RH_CORE_WONDERSWAN);
    assert(rh_core_from_namespace("wsc") == RH_CORE_WONDERSWAN);
    return 0;
}
