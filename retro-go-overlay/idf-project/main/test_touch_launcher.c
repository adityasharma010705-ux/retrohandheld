#include <assert.h>
#include <string.h>

#include "touch_launcher.h"

int main(void)
{
    rh_launcher_state_t launcher;
    rh_touch_launcher_state_t touch;
    rh_xpt2046_calibration_t calibration = {
        .x_min = 0, .x_max = 4095, .y_min = 0, .y_max = 4095,
        .swap_xy = false, .invert_x = false, .invert_y = false
    };
    rh_xpt2046_sample_t sample = {
        .raw_x = 2000, .raw_y = 1800, .z1 = 100, .z2 = 200, .touched = true
    };

    rh_launcher_init(&launcher);
    rh_touch_launcher_init(&touch);

    /* A tap in the second row opens Games Library. */
    assert(rh_touch_launcher_update(&touch, &launcher, &sample,
                                    &calibration, 480, 320) == 1);
    assert(launcher.selected == RH_LAUNCHER_GAMES);
    assert(launcher.active == RH_LAUNCHER_GAMES);

    /* A held finger must not repeatedly trigger actions. */
    assert(rh_touch_launcher_update(&touch, &launcher, &sample,
                                    &calibration, 480, 320) == 0);

    rh_rom_entry_t roms[2] = {0};
    strcpy(roms[0].filename, "mario.nes");
    roms[0].system = RH_ROM_SYSTEM_NES;
    strcpy(roms[1].filename, "zelda.gb");
    roms[1].system = RH_ROM_SYSTEM_GB;
    rh_launcher_set_roms(&launcher, roms, 2);

    /* Release, then tap the second ROM row to request its launch. */
    sample.touched = false;
    assert(rh_touch_launcher_update(&touch, &launcher, &sample,
                                    &calibration, 480, 320) == 0);
    sample.touched = true;
    sample.raw_y = 3500;
    assert(rh_touch_launcher_update(&touch, &launcher, &sample,
                                    &calibration, 480, 320) == 1);
    const rh_rom_entry_t *launch = rh_launcher_consume_launch_request(&launcher);
    assert(launch && strcmp(launch->filename, "zelda.gb") == 0);

    /* Release, then tap the footer to go back home. */
    sample.touched = false;
    assert(rh_touch_launcher_update(&touch, &launcher, &sample,
                                    &calibration, 480, 320) == 0);
    sample.touched = true;
    sample.raw_y = 4095;
    assert(rh_touch_launcher_update(&touch, &launcher, &sample,
                                    &calibration, 480, 320) == 1);
    assert(launcher.active == RH_LAUNCHER_HOME);
    assert(launcher.selected == RH_LAUNCHER_HOME);

    /* Header taps are ignored. */
    sample.touched = false;
    rh_touch_launcher_update(&touch, &launcher, &sample,
                             &calibration, 480, 320);
    sample.touched = true;
    sample.raw_y = 100;
    assert(rh_touch_launcher_update(&touch, &launcher, &sample,
                                    &calibration, 480, 320) == 0);
    return 0;
}
