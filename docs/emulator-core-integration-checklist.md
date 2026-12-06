# Emulator Core Integration Checklist

Branch: retro-go-port
Target: ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM)

This checklist turns docs/emulator-expansion-plan.md into a staged implementation sequence. It is a work plan; checked boxes mean completed work only.

## Gate 0 — Hardware and build baseline

- [ ] Confirm the exact ESP32-S3 module/board variant and Arduino/ESP-IDF toolchain versions.
- [ ] Confirm the actual microSD SPI wiring and voltage-safe logic levels.
- [ ] Confirm ILI9488 display driver, rotation, backlight control, and touch-controller identity.
- [ ] Confirm all GPIO assignments; keep GPIO19/20 reserved for native USB.
- [ ] Confirm audio I2S wiring and amplifier power.
- [ ] Build the unmodified target scaffold and record the exact compiler/toolchain output.
- [ ] Keep hardware_flash_allowed disabled until the bring-up checklist is complete.

## Gate 1 — Existing core baseline

For each existing core, record a build result and run at least one legally obtained homebrew/public-domain test ROM.

| Core | Build | Video | Audio | Input | Save/load | 30-minute run |
|---|---|---|---|---|---|---|
| GB | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| GBC | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| NES | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| SNES | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| Game & Watch | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| SMS | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| Game Gear | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| SG-1000 | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| ColecoVision | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| PC Engine | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |
| Atari Lynx | [ ] | [ ] | [ ] | [ ] | [ ] | [ ] |

Do not mark a system supported merely because its menu entry exists or its source compiles.

## Gate 2 — Additional candidate cores

Investigate one core at a time, starting with the smallest memory/CPU footprint and cleanest ESP32/embedded port. For each candidate:

- [ ] Identify upstream source and license.
- [ ] Verify the license permits the intended distribution.
- [ ] Verify the core has no desktop-only dependencies that block ESP32.
- [ ] Measure static RAM/PSRAM and flash usage.
- [ ] Port audio/video/input to the project's interfaces.
- [ ] Add a build option so experimental cores can be excluded.
- [ ] Build and test using homebrew/public-domain content.
- [ ] Document known limitations before adding a launcher entry.

Suggested investigation order: Atari 2600, Atari 7800, Neo Geo Pocket, WonderSwan, MSX, Commodore 64, Atari 5200. This is a research order, not a guarantee of feasibility.

## Gate 3 — Launcher and storage

- [ ] Keep ROM files on microSD; do not embed copyrighted ROMs in firmware.
- [ ] Use per-system folders and documented supported extensions.
- [ ] Handle missing BIOS files with a clear on-screen message.
- [ ] Handle corrupt/unsupported ROMs without crashing the launcher.
- [ ] Keep save files and save states in separate per-system directories.
- [ ] Avoid writing save data continuously; flush safely and handle card removal.

## Performance acceptance

For each tested game record:
- Average and worst-case frame rate / frame time.
- Audio underruns, crackling, or desynchronization.
- Input responsiveness.
- Memory high-water mark.
- Whether save/load works.
- Stability after at least 30 minutes.

A system is "stable" only when representative games pass these checks. Use "experimental" for partial compatibility and omit unsupported systems from the normal launcher.

## Explicit non-goals for this ESP32-S3 target

Do not add launcher promises for Nintendo DS, PlayStation, Nintendo 64, PSP, Saturn, Dreamcast, GameCube, or Wii without a demonstrated port and measured acceptable performance on this exact hardware.

## Current state

No additional emulator core has been integrated by creating this checklist. The repository's hardware GPIO map and flash permission must remain unconfirmed/disabled until physical bring-up is complete.
