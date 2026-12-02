# Retro-Go integration findings (pinned upstream)

Reviewed at upstream commit `4ced120669750ca7228fd0414211430c1d923166`.

## Confirmed source architecture
- Retro-Go is an ESP-IDF component registered from `components/retro-go/CMakeLists.txt`.
- The emulator application entry point is `retro-core/main/main.c`; it calls `rg_system_init(AUDIO_SAMPLE_RATE, NULL, NULL)`, dispatches by the configured app namespace, and falls through to the launcher only when no emulator namespace matches. The custom target now compiles the GB/GBC, NES, SMS/Game Gear/SG-1000, PC Engine, Atari Lynx, Game & Watch, and SNES frontend sources and their core components; the ROM catalog also recognizes ColecoVision formats through the SMSPlus frontend.
- The upstream `retro-core/main/main_launcher.c` is a stub. The real launcher application lives in `launcher/main`; the custom target now compiles its main/UI/browser/application sources and links against the existing Retro-Go component APIs. Its `app_main` is renamed and invoked only behind `RH_HARDWARE_WIRING_CONFIRMED`, so the diagnostic boot remains safe while pins are unverified.
- The Retro-Go input API is a 14-key bitmask (`RG_KEY_UP/DOWN/LEFT/RIGHT/SELECT/START/MENU/OPTION/A/B/X/Y/L/R`). The project's dual-stick plus 4x4 matrix pipeline is now attached through a target-specific `rg_input.c` hook and maps its logical buttons into the 14-key mask; either analog stick can control the D-pad (left stick takes priority when both are moved); physical polling remains disabled until the wiring flag and pin/channel map are verified.
- Retro-Go's display API uses a driver callback table and RGB565 frame buffers. The custom ILI9488 bridge converts transfers to RGB666 for the panel.
- Upstream storage exposes a filesystem abstraction through `rg_storage_init`, file and directory operations, and ROM paths. The custom target now delegates SD mounting to this native storage owner; the local SDSPI mount is retained only for the standalone scaffold to prevent a double mount.
- Upstream audio and input are initialized through the Retro-Go system lifecycle. MAX98357 is electrically an I2S external DAC and the pinned Retro-Go `rg_audio_driver_i2s` already implements the external-DAC path using `RG_GPIO_SND_I2S_BCK/WS/DATA`; the target enables `RG_AUDIO_USE_EXT_DAC=1` and supplies those macros. It will become active when the real Retro-Go runtime starts, but remains physically disabled while the GPIOs are `-1`.

## Port decisions
1. Keep the diagnostic PlatformIO build separate from the ESP-IDF target build.
2. Pin the upstream source revision and retain GPL-2.0 attribution; CI fetches the exact commit and checks its `COPYING` license.
3. Apply a local overlay to add `RG_TARGET_RETROHANDHELD`, select the custom ILI9488 callback bridge, and compile the display adapter as part of the upstream component.
4. Keep every GPIO at -1, keep `RH_HARDWARE_WIRING_CONFIRMED=0`, keep touch disabled and never auto-flash.
5. The custom target compiles, but this is not proof that the panel or any peripheral works electrically.
6. The Retro-Go input hook and matrix/joystick adapter are implemented; keep `RH_HARDWARE_WIRING_CONFIRMED=0` until all matrix GPIOs, ADC1 channels, stick centers, and axis polarity are verified.
7. Use Retro-Go `rg_storage_init()` as the sole SD/SPI mount owner in firmware builds; the local SDSPI mount must never be called in parallel. Verify SPI host and GPIO assignments before enabling the storage runtime.
8. Real upstream launcher sources and GUI component are now included in the target build. The launcher runtime is compiled but gated behind `RH_HARDWARE_WIRING_CONFIRMED`; enable it only after the verified board pin map and all peripheral drivers are ready.
9. Audio software path is already provided by upstream I2S external-DAC support for MAX98357; confirm the three I2S pins, then validate speaker output during hardware bring-up.
10. Hardware bring-up and flashing remain blocked on a verified wiring map and physical validation.

## ROM catalog integration
- ROM catalog scans supported files through four directory levels and preserves relative paths. ZIP and `.rom` archives are classified by any matching system folder in their path, including nested folders; GB/GBC/NES/SMS/Game Gear/PC Engine/Game & Watch/Coleco/Lynx layouts are covered by host tests. Game & Watch ZIP is added to the upstream launcher extension list.

## SD storage integration
- `storage_service.c` now selects the native Retro-Go storage API when compiled with `RETRO_GO`; it checks `rg_storage_ready()`, requires the configured mount point to match `RG_STORAGE_ROOT`, creates the ROM/save/system and Retro-Go BIOS/cache/config/save directories without formatting, and scans `/sd/roms`.
- The local `rh_sd_card_mount()` path remains only for the standalone scaffold build. The custom target does not call it, avoiding duplicate SPI bus initialization and FAT mounting.
- Runtime activation remains intentionally blocked while the target GPIO macros are `-1`.

## CI status
- Workflow #529 is the latest successful validation at the time of this update; all three jobs (Retro-Go custom target, ESP-IDF scaffold, and host compile/tests) passed. Workflow #530 is running for the latest documentation correction.
- Workflow #520 was a detailed validation checkpoint: all three jobs passed, including host tests for controller/joystick pipeline, ILI9488 protocol, XPT2046 protocol/calibration and touch-to-launcher integration, plus the linked Retro-Go custom target.
- Workflow #520 passed all three CI jobs on commit `3da2b9a499b79d7cef10fe3fe7d22ff74f2e20cc`: ESP-IDF scaffold, full host tests, and the linked Retro-Go custom target.
- The final linked image is `retrohandheld.bin`, measured at 1,158,688 bytes against the 16,711,680-byte `retro-core` app partition (93% free). The build's ESP-IDF memory summary separates a small dedicated IRAM region (16,383 / 16,384 bytes, one byte free) from the combined DIRAM region (154,104 / 341,760 bytes used, 187,656 bytes free). The 1-byte figure is not total instruction-accessible RAM: DIRAM still has substantial headroom. Preserve the distinction when reviewing linker placement; inspect the map file before any memory-layout change.
- The dispatcher, input adapter, and ILI9488 transport are retained in the linked image. CI verifies compilation and image/partition size, not physical boot or gameplay.
- All GPIOs remain unassigned and `RH_HARDWARE_WIRING_CONFIRMED=0`. Do not flash this compile-only image to the handheld.

## Runtime dispatch
- Upstream `launcher/main/applications.c` calls `rg_system_switch_app(partition, short_name, rom_path, flags)` after a ROM is selected.
- The unified boot dispatcher initializes Retro-Go once, reads the saved namespace, and selects the GB/GBC, NES, SMS/Game Gear/ColecoVision, PCE, Game & Watch, SNES, or Lynx frontend; unknown namespaces safely fall back to the launcher.
- The launcher is patched to use `rg_system_reinit()` so its event handlers reuse the initialized system. Launcher and all supported core registrations use the same `retro-core` factory app partition; app selection persists the namespace and ROM path and reboots the same image.
- The dispatcher, input adapter and display transport are explicitly retained at link time even while physical runtime remains gated. CI confirms the complete image links, but on-device reboot, ROM launch, and return-to-launcher still require hardware validation.

## Memory headroom
- Workflow #520 reports a dedicated IRAM subsection at 16,383 / 16,384 bytes (one byte free), while the combined DIRAM region is 154,104 / 341,760 bytes used with 187,656 bytes free. These are separate linker memory regions; do not interpret the tiny dedicated IRAM subsection as total instruction RAM exhaustion. Review the linker map and placement before changing IRAM attributes; never move ISR-critical routines to flash blindly.

## Driver progress
- Added a host-tested ILI9488 protocol core and an ESP-IDF SPI adapter. The RGB565 conversion now correctly consumes Retro-Go's high-byte-first framebuffer byte stream (Retro-Go byte-swaps RGB565 words upstream); black/red/green/blue/white assertions and the full custom-target build passed in workflow #520.
- Added a Retro-Go display-callback bridge and selected it with `RG_SCREEN_DRIVER=2`.
- The bridge remains guarded by `RH_HARDWARE_WIRING_CONFIRMED=0`; no panel initialization occurs on hardware.
- Display rotation, backlight control, panel-specific power/gamma sequence, SPI clock, electrical interface and SD/display bus sharing remain unverified.
- XPT2046 is identified, but its runtime GPIO assignment and calibration remain disabled.
- Joystick ADC channels and 4x4 matrix GPIOs remain unassigned; MAX98357 I2S pins remain unassigned.

## Unified app image and partition
- The upstream launcher uses `rg_system_switch_app(partition, namespace, ROM path, flags)` and checks app availability by ESP partition label. A two-image layout is not required if all frontends and launcher are linked into one firmware image.
- The current design uses one 16 MB factory application partition labelled `retro-core`; launcher registrations already use this partition label. Namespace and ROM path are stored in Retro-Go settings, then the same image restarts and the local boot dispatcher selects the matching frontend.
- `retrohandheld_boot.c` initializes Retro-Go exactly once and dispatches supported namespaces; the launcher entry point reuses the initialized system with `rg_system_reinit()`.
- This is a compile-stage integration only. Validate the partition table, image size, boot config persistence, startup-once behavior, and real SD ROM launch before enabling runtime on the physical handheld.

## Namespace dispatch regression tests
- Namespace-to-core mapping now lives in the hardware-independent `retrohandheld_core_dispatch.c` module.
- Host tests cover null/empty/unknown namespace fallback to the launcher and all supported namespaces: GB/GBC, NES, SMS/Game Gear/ColecoVision, PCE, Game & Watch, SNES, and Lynx.
- The upstream overlay script checks that every active launcher registration using the `retro-core` partition has a matching supported namespace. Applications registered against other partitions (for example GBA, Mega Drive, Doom, and MSX) remain unavailable in this single-image build and are skipped by Retro-Go's partition check.
- Namespace mapping, active launcher registration consistency, and the full linked target passed CI in #504. It remains compile-only and does not prove actual SD-card game launch or return-to-launcher behavior on hardware.
