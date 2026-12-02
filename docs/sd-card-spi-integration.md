# SPI microSD integration

## Current Retro-Go firmware path

The unified Retro-Go target uses the upstream Retro-Go storage subsystem as the **single owner** of the SD/SPI mount:

- Mount point: `/sd` (`RG_STORAGE_ROOT`).
- SPI host: `SPI3_HOST` (`RG_STORAGE_SDSPI_HOST`).
- Display host: `SPI2_HOST` (`RG_SCREEN_HOST`), separate from the SD host.
- The launcher and emulator cores use Retro-Go's mounted storage API; do not mount the same card a second time with `rh_sd_card_mount()`.
- The boot/storage path must never format the card automatically. The local storage service creates expected directories without formatting.
- The Retro-Go storage initialization is reached through `rg_system_init()`; the custom launcher calls `rg_system_reinit()` so the unified image does not initialize the system twice.

The external SD module is the intended storage device. The display's onboard SD socket is not used. A regulator IC or 74LVC125A buffer on a module does not, by itself, confirm the module's exact supply and signal-level behavior. Check its pin labels, regulator output, buffer direction/enable pins, and 3.3 V logic compatibility before connecting it.

## Standalone ESP-IDF adapter

The repository also retains a standalone configurable adapter for non-Retro-Go diagnostics:

- `sd_card_config.c/.h`: hardware-neutral configuration validation, covered by host tests.
- `sd_card_spi_espidf.c/.h`: ESP-IDF SDSPI/FAT/VFS mount and unmount adapter.
- `storage_service.c/.h`: in standalone mode, mounts using the supplied configuration, creates `roms`, `saves`, `savestates`, `screenshots`, and system folders, then scans `/sd/roms`.
- It uses the configured target's `RG_STORAGE_SDSPI_HOST` (currently `SPI3_HOST`); it does not hard-code the display's SPI2 bus.
- `format_if_mount_failed` is caller-controlled by this diagnostic adapter. Pass zero to preserve the card if mounting fails. The Retro-Go runtime path does not use this adapter.

## Hardware boundary

No GPIO map is approved yet. All SD, display, touch, button, joystick, and audio GPIO macros remain `-1`, and `RH_HARDWARE_WIRING_CONFIRMED` remains zero. Do not wire from sample values in tests. The standalone host tests use fictional GPIO values solely to exercise configuration validation.

The separate SD module's SCLK, MOSI, MISO, CS, VCC, and GND must be checked against the actual ESP32-S3 board and module revision before hardware initialization is enabled. The display is on SPI2 and SD is assigned SPI3 in the target profile, so the firmware does not assume a shared display/SD bus. XPT2046 sharing must be decided from the actual display breakout and verified wiring, not assumed.

## ROM folder layout

The intended card layout is:

```text
/ (microSD)
├── roms/
│   ├── gb/
│   ├── gbc/
│   ├── nes/
│   ├── sms/
│   ├── gg/
│   ├── pce/
│   ├── gw/
│   ├── lnx/
│   └── col/
├── saves/
├── savestates/
├── screenshots/
└── retro-go/
    ├── bios/
    ├── cache/
    ├── config/
    └── saves/
```

Place legally obtained ROMs in `/sd/roms`. The hardware-independent catalog scans subfolders up to four levels deep and preserves relative paths. ZIP and `.rom` archives are assigned to a system by a matching directory component anywhere in their relative path; examples include `roms/nes/homebrew/Contra.zip` and `roms/gw/Watch.zip`. Plain files use their extensions. The upstream Retro-Go launcher has its own browser and emulator launch path; catalog unit tests do not substitute for a physical ROM-launch test.

## Current status

- SD mount ownership and the separate SPI host configuration are checked by CI.
- Nested ZIP/ROM classification and ROM catalog scanning have host regression tests.
- Game & Watch ZIP support is added to the upstream launcher overlay.
- The SD GPIOs remain unassigned, and no physical card mount, ROM load, save, or emulator launch has been tested.
- Do not treat the current compile-only firmware artifact as flash-ready.
