# Retro-Go upstream pin and licensing audit

## Source identity

- Upstream: https://github.com/ducalex/retro-go
- Local immutable source pin: `4ced120669750ca7228fd0414211430c1d923166`
- Pin manifest: `retro-go-overlay/upstream.json`
- Upstream license declaration: GPL-2.0; upstream repository contains `COPYING`.
- Integration model: CI fetches the exact commit, applies the RetroHandheld target overlay, and builds the resulting custom target. Upstream is not copied into the repository; the exact source identity is recorded by the manifest and CI.

## Upstream capability and compatibility notes

The upstream project documents support for ESP32-S3 development hardware and several handheld targets. Its release history lists Retro-Go 1.46 (8 November 2025). The repository README lists NES, SNES, Game Boy, Game Boy Color, Game & Watch, Sega 8/16-bit systems, ColecoVision, PC Engine, Atari Lynx and DOOM among supported systems. Emulator availability does not imply every system will run at full speed on this custom board.

The upstream license page states GPLv2 for the project with exceptions, including the fMSX component's custom non-commercial license and the Lynx component's zlib license. Preserve upstream notices and each component's own license; do not treat the whole source tree as uniformly GPL-only when redistributing bundled components.

## Why the current pin is not automatically advanced

The custom target currently builds against the immutable commit above. Upstream has newer published release history, but changing the pin without checking target API changes, component licensing, memory/partition use, and emulator build compatibility would make the integration less reproducible. Keep the existing pin until a deliberate upgrade is reviewed and CI passes.

## Hardware safety boundary

- Keep all target GPIO assignments unassigned.
- Keep touch-controller runtime disabled until the actual controller and wiring are identified.
- Keep peripheral initialization behind the hardware-confirmation gate.
- CI is compile validation only. Never describe its artifacts as flash-ready or hardware-compatible.
- Do not flash hardware as part of this workflow.

## Next engineering checks

1. Compare the pinned tree with the intended newer upstream release before any pin update.
2. Audit each imported component's license and preserve attribution.
3. Add an ESP-IDF SD-SPI adapter only after defining a board-neutral configuration contract and host-testable lifecycle/error handling.
4. Continue host tests for display transfer boundaries, input adapter lifecycle, I2S error cleanup and SD mount/unmount behavior.
5. Enable no production pins until the physical wiring is inspected and explicitly approved.
