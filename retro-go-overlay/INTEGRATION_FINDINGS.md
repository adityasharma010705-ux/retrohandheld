# Retro-Go integration findings (pinned upstream)

Reviewed at upstream commit `4ced120669750ca7228fd0414211430c1d923166`.

## Confirmed source architecture
- Retro-Go is an ESP-IDF component with CMake component registration (`components/retro-go/CMakeLists.txt`).
- Its display implementation selects a target-specific header from `rg_display.c`; the pinned ESP32-S3 devkit target uses the ILI9341/ST7789 path at 320x240, so it is not a drop-in match for this 480x320 ILI9488 panel.
- Retro-Go's display pipeline produces RGB565 high-byte-first line buffers. The ILI9488 serial-SPI adapter converts these to RGB666 (three bytes per pixel).
- Upstream I2S audio uses the ESP-IDF I2S driver. The custom target enables the external-DAC compile path for MAX98357 integration, but I2S pins are all -1 and audio initialization is not called.
- Upstream storage supports SDSPI. The compile-only profile selects SPI3 as a candidate host while the display uses SPI2; this is a software placeholder, not a verified board/bus allocation.

## Port decisions
1. Keep the diagnostic PlatformIO build separate from the ESP-IDF target build.
2. Pin the upstream source revision and retain GPL-2.0 attribution; CI fetches the exact commit and checks its `COPYING` license.
3. Apply a small local overlay to add `RG_TARGET_RETROHANDHELD`, select a custom ILI9488 callback bridge, and compile the display adapter as part of the upstream component.
4. Keep every GPIO at -1, keep `RH_HARDWARE_WIRING_CONFIRMED=0`, keep touch disabled and never auto-flash.
5. Continue controller mapping without assigning pins; the existing dual-joystick/button pipeline is host-tested but not yet wired into Retro-Go's input API.
6. Compile the MAX98357 I2S path and SDSPI path with unassigned pins; actual initialization and bus coordination remain blocked on verified wiring.
7. Integrate the launcher/runtime and emulator cores only after the custom target compiles and the hardware interfaces are confirmed.

## CI status
- Run #152 on commit `34bc0fbc021bbcb0a884dad7f82045b1e81b619c` passed all three jobs: PlatformIO diagnostics, isolated ESP-IDF scaffold, and pinned Retro-Go component compile. The ESP-IDF scaffold and diagnostic artifacts were uploaded successfully.
- Run #151 failed in both ESP-IDF jobs because the ESP-IDF adapter header did not declare its adapter/config types and the RGB666 transfer used a two-byte-per-pixel length. The header was completed and the transfer length corrected to three bytes per pixel; run #152 verified the fix.
- The next CI milestone is the new `RG_TARGET_RETROHANDHELD` overlay build. Its artifact is explicitly compile-only and must not be flashed.

## Driver progress
- Added a host-tested ILI9488 protocol core and an ESP-IDF SPI adapter.
- Added a Retro-Go display-callback bridge. It is guarded by `RH_HARDWARE_WIRING_CONFIRMED=0`, so the custom target can compile without initializing the physical panel.
- Display rotation, backlight control, panel-specific power/gamma sequence, SPI clock, electrical interface and SD/display bus sharing remain unverified.
- Touch controller is unknown and remains disabled.
