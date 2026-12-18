# Emulator Expansion Plan — RetroHandheld (ESP32-S3 N16R8)

This document records the request to include the broadest practical set of emulator cores on the RetroHandheld. It is a compatibility roadmap, not a claim that every listed core is already integrated or tested.

## Hardware limits and policy

- Target: ESP32-S3, 16 MB flash, 8 MB PSRAM, 480x320 ILI9488 SPI display, microSD storage.
- Prefer cores with a realistic chance of stable frame pacing and usable audio on this target.
- Keep optional cores selectable at build time. Do not force every core into one firmware image if flash, RAM, or build dependencies make that unsafe.
- Store ROMs and game data on microSD; firmware/core code remains in flash.
- Do not advertise a system as supported until it builds for this exact target and representative games pass video, audio, controls, save/load, and long-run tests.
- Do not overclock the ESP32-S3 as a substitute for optimization.

## Tier 1 — Existing Retro-Go family to retain and validate

| System | Status in this project | Notes |
|---|---|---|
| Nintendo Entertainment System (NES) | Integrated in current RetroHandheld image | Validate broad game compatibility and audio |
| Game Boy (GB) | Integrated in current RetroHandheld image | Strong target |
| Game Boy Color (GBC) | Integrated in current RetroHandheld image | Strong target |
| Super Nintendo (SNES) | Integrated in current RetroHandheld image | Per-game performance testing; demanding games may slow down |
| Game & Watch | Integrated in current RetroHandheld image | Lightweight |
| Sega SG-1000 | Launcher format routed through SMS core | Validate game launch and input |
| Sega Master System | Integrated through SMS core | Validate game launch and input |
| Sega Game Gear | Integrated through SMS core | Validate game launch and input |
| Sega Genesis / Mega Drive | Integration added; build validation pending | Gwenesis frontend and core added to unified target; no device validation yet |
| ColecoVision | Launcher format routed through SMS core | Validate BIOS handling and game launch |
| NEC PC Engine / TurboGrafx-16 | Integrated in current RetroHandheld image | Validate game launch and audio |
| Atari Lynx | Integrated in current RetroHandheld image | Validate game launch and input |
| Game Boy Advance (GBA) | Integrated from gpSP / GBSP frontend in current build | Performance and compatibility still need on-device testing; demanding titles may be slow |

## Tier 2 — Additional low/medium-complexity candidates to investigate

These are candidates, not yet integrated or guaranteed to run well. A concrete source lead is [geo-tp/Cardputer-Game-Station-Emulators](https://github.com/geo-tp/Cardputer-Game-Station-Emulators), which includes Neo Geo Pocket, WonderSwan, Atari 2600/7800, MSX, GX4000 and other cores. Its author reports low memory usage, but those cores are not drop-in Retro-Go apps: each needs an app wrapper, ROM/catalog integration, input/audio/display adaptation, licensing review, and build plus device testing. A separate ESP32-S3 Retro-Go fork reports experimental WonderSwan and Neo Geo Pocket support; that is evidence of feasibility, not proof for this hardware or this branch.

- Atari 2600
- Atari 7800
- Atari 5200 (likely with compatibility/BIOS limitations)
- Neo Geo Pocket and Neo Geo Pocket Color
- WonderSwan and WonderSwan Color (color titles may be slower)
- MSX / MSX2 (may require user-supplied BIOS files)
- Commodore 64 (disk-drive and multi-load limitations may apply)
- Additional Game Boy / NES core alternatives only if they improve compatibility or performance.

## Tier 3 — Arcade and game-engine ports (not conventional console emulators)

Investigate as separate optional apps/ports, with a small tested game list:

- MAME 0.37-era 8-bit arcade subset; not full modern MAME.
- DOOM engine (use legally obtained game data or free data such as Freedoom).
- Wolfenstein 3D and similar lightweight ports, subject to memory and performance tests.
- Other lightweight open-source game ports only after separate feasibility review.

## Explicit exclusions for this hardware target

Do not promise or add these as supported without a proven ESP32-S3 implementation and measured performance:

- Nintendo DS (including Pokémon Platinum)
- PlayStation / PS1
- Nintendo 64
- PSP
- Sega Saturn / Dreamcast
- GameCube / Wii
- Modern arcade systems or full MAME catalog

These systems generally exceed the practical CPU, memory, graphics, or software-port budget of this ESP32-S3 handheld.

## Build and validation sequence

1. Preserve known-good tests for SD initialize/read/write and display; touch is intentionally disabled in this build.
2. Verify the target GPIO map and physical hardware bring-up before treating the image as playable.
3. Build Tier 1 cores first; keep each optional app/core independently selectable where possible.
4. Test one legally obtained homebrew or public-domain title per system first.
5. Record per-game average/minimum frame rate, audio glitches, input latency, save-state behavior, and stability after 30 minutes.
6. Add Tier 2 candidates one at a time only if they do not destabilize Tier 1.
7. Add arcade/game ports as separate optional apps, not as promises of complete platform compatibility.
8. Publish a tested compatibility list; label experimental systems clearly.

## Current implementation status

This file is a roadmap/specification only. It does not itself add emulator source code, change partition sizes, create binaries, or make the firmware flash-ready. The current CMake image originally compiled GBC, NES, SMS-family, Game & Watch, PC Engine, Lynx and GBA frontends. The current branch now contains unified-image source integration, launcher routing and ROM catalog entries for Genesis/Mega Drive, MSX, Neo Geo Pocket and WonderSwan. The extra-core workflow currently needs a successful end-to-end build before any of these additions can be called build-validated; none has been physically tested on the handheld. Atari 2600/7800 and C64 remain candidates, not integrated.
