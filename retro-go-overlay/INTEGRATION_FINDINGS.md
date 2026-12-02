# Retro-Go integration findings (pinned upstream)

Reviewed at upstream commit `4ced120669750ca7228fd0414211430c1d923166`.

## Confirmed source architecture
- Retro-Go is an ESP-IDF component registered from `components/retro-go/CMakeLists.txt`.
- The emulator application entry point is `retro-core/main/main.c`; it calls `rg_system_init(AUDIO_SAMPLE_RATE, NULL, NULL)`, dispatches by the configured app namespace, and falls through to the launcher only when no emulator namespace matches. The custom target now compiles the GB/GBC, NES, SMS/Game Gear/SG-1000, PC Engine, Atari Lynx, and Game & Watch frontend sources and their core components; the ROM catalog also recognizes ColecoVision formats through the SMSPlus frontend.
- The upstream `retro-core/main/main_launcher.c` is currently a stub that calls `rg_system_exit()`; the actual launcher is a separate component at `retro-core/components/launcher` and is not part of the custom target's current ESP-IDF project.
- The Retro-Go input API is a 14-key bitmask (`RG_KEY_UP/DOWN/LEFT/RIGHT/SELECT/START/MENU/OPTION/A/B/X/Y/L/R`). The project's dual-stick plus 4x4 matrix pipeline is now attached through a target-specific `rg_input.c` hook and maps its logical buttons into the 14-key mask; physical polling remains disabled until the wiring flag and pin/channel map are verified.
- Retro-Go's display API uses a driver callback table and RGB565 frame buffers. The custom ILI9488 bridge converts transfers to RGB666 for the panel.
- Upstream storage exposes a filesystem abstraction through `rg_storage_init`, file and directory operations, and ROM paths. The custom target now delegates SD mounting to this native storage owner; the local SDSPI mount is retained only for the standalone scaffold to prevent a double mount.
- Upstream audio and input are initialized through the Retro-Go system lifecycle; the local MAX98357 and controller adapters are not yet connected to those lifecycle calls.

## Port decisions
1. Keep the diagnostic PlatformIO build separate from the ESP-IDF target build.
2. Pin the upstream source revision and retain GPL-2.0 attribution; CI fetches the exact commit and checks its `COPYING` license.
3. Apply a local overlay to add `RG_TARGET_RETROHANDHELD`, select the custom ILI9488 callback bridge, and compile the display adapter as part of the upstream component.
4. Keep every GPIO at -1, keep `RH_HARDWARE_WIRING_CONFIRMED=0`, keep touch disabled and never auto-flash.
5. The custom target compiles, but this is not proof that the panel or any peripheral works electrically.
6. The Retro-Go input hook and matrix/joystick adapter are implemented; keep `RH_HARDWARE_WIRING_CONFIRMED=0` until all matrix GPIOs, ADC1 channels, stick centers, and axis polarity are verified.
7. Use Retro-Go `rg_storage_init()` as the sole SD/SPI mount owner in firmware builds; the local SDSPI mount must never be called in parallel. Verify SPI host and GPIO assignments before enabling the storage runtime.
8. Integrate the real launcher component and only the emulator cores supported by the target build; do not treat the stub `main_launcher.c` as a usable launcher.
9. Integrate MAX98357 I2S with the upstream audio lifecycle after its pins are confirmed.
10. Hardware bring-up and flashing remain blocked on a verified wiring map and physical validation.

## ROM catalog integration
- ROM catalog scans supported files through four directory levels; ZIP archives are classified for GB/GBC/NES/SMS/Game Gear/PC Engine/Game & Watch when placed in a matching system folder (`gb`, `gbc`, `nes`, `sms`, `gg`, `pce`, or `gw`); Coleco `.rom` files are identified inside `col/`. The corresponding upstream emulator frontends contain ZIP-loading paths.

## SD storage integration
- `storage_service.c` now selects the native Retro-Go storage API when compiled with `RETRO_GO`; it checks `rg_storage_ready()`, requires the configured mount point to match `RG_STORAGE_ROOT`, creates the ROM/save/system and Retro-Go BIOS/cache/config/save directories without formatting, and scans `/sd/roms`.
- The local `rh_sd_card_mount()` path remains only for the standalone scaffold build. The custom target does not call it, avoiding duplicate SPI bus initialization and FAT mounting.
- Runtime activation remains intentionally blocked while the target GPIO macros are `-1`.

## CI status
- Workflow run #340 on commit `f324dd4a77638b8d146adb1d1663eb8eb9e725f4` passed all three jobs: all 25 host-test steps, the ESP-IDF scaffold build, and the pinned Retro-Go custom-target build.
- Run #340 uploaded three artifacts: `esp32s3-diagnostic-build`, `retrohandheld-custom-target-ci`, and `retrohandheld-idf-scaffold`. These are CI build outputs/manifests and compile-only artifacts; none is a verified playable release image.
- The custom Retro-Go target compiled with all GPIOs disabled. Physical display, touch, SD, controls, and audio have not been tested.

## Driver progress
- Added a host-tested ILI9488 protocol core and an ESP-IDF SPI adapter.
- Added a Retro-Go display-callback bridge and selected it with `RG_SCREEN_DRIVER=2`.
- The bridge remains guarded by `RH_HARDWARE_WIRING_CONFIRMED=0`; no panel initialization occurs on hardware.
- Display rotation, backlight control, panel-specific power/gamma sequence, SPI clock, electrical interface and SD/display bus sharing remain unverified.
- XPT2046 is identified, but its runtime GPIO assignment and calibration remain disabled.
- Joystick ADC channels and 4x4 matrix GPIOs remain unassigned; MAX98357 I2S pins remain unassigned.
