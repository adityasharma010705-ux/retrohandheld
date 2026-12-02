# SPI microSD integration

The firmware now contains a configurable ESP-IDF SDSPI mount adapter:

- `sd_card_config.c/.h`: hardware-neutral validation, covered by a host test.
- `sd_card_spi_espidf.c/.h`: ESP-IDF FAT/VFS mount and unmount adapter.
- `storage_service.c/.h`: mounts the card, creates `/sdcard/roms` if needed, verifies it is a directory, and fills the launcher's ROM list.
- The adapter mounts the card at the caller-supplied mount point and does not choose GPIOs.
- Formatting on mount failure is disabled by default only when the caller passes `format_if_mount_failed = 0`; the adapter never silently formats a card.

## Important hardware boundary

No GPIO map is approved yet. Do not wire from sample values in tests. The host test uses fictional GPIO values solely to exercise validation.

The adapter currently targets ESP32-S3 `SPI2_HOST`. The ILI9488 ESP-IDF adapter also supports SPI2 and initializes its bus itself. For a shared SPI2 bus, initialize the TFT bus first with the actual shared MISO pin configured, then mount the SD card with `bus_already_initialized = 1`. The TFT's own SDO/MISO output should remain disconnected unless the specific display board is verified to release the line when deselected. XPT2046 T_DO and SD MISO can share the bus with separate chip-select signals.

If the TFT bus was initialized without a MISO GPIO, do not assume the SD card or XPT2046 can use that bus: the bus must be initialized with the verified MISO line. If the display uses SPI3, this SD adapter must be extended to accept the same host before use.

## Separate SD module checks

The separate SD module is the intended storage device; the TFT's onboard SD socket is not used. A regulator and a 74LVC125A on a module do not by themselves prove the module's supply and signal-level behavior. Confirm the actual module's pin labels, buffer orientation, and 3.3 V logic compatibility before connecting it.

## Mount configuration contract

The caller must supply four distinct, verified GPIO numbers, a mount point beginning with `/`, positive file-count/frequency/allocation settings, and whether SPI2 is already initialized. The adapter does not set a pin map or initialize hardware from `app_main` yet.

## Current status

This is an integration layer, not proof of working SD hardware. The mount path still needs ESP-IDF CI confirmation and physical card testing. The storage service now performs the mount, `/roms` directory setup, and launcher catalog scan when called with a verified configuration. The application does not call it yet because the board/module GPIOs remain unverified.

The launcher displays up to ten ROM filenames at a time, supports wraparound selection, and exposes `rh_launcher_consume_launch_request()` to hand the selected catalog entry to a future emulator-launch adapter. This is only the handoff point; it does not start an emulator yet.

The catalog also maps each supported ROM system to the corresponding upstream Retro-Go app namespace (`gb`, `gbc`, `nes`, `sms`, `gg`, `lnx`, `pce`). This prepares the handoff metadata, but the actual partition/app switch and emulator boot sequence are not wired yet.
