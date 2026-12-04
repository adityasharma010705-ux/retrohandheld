# RetroHandheld physical layout requirements

## Confirmed display placement

The owner has confirmed that the 480 x 320 ILI9488 display is mounted horizontally (landscape) in the centre of the front panel, matching the supplied prototype photograph.

The target profile already describes a 480 x 320 panel with landscape rotation. The current MADCTL/BGR setting remains provisional until the actual panel is tested.

## Control layout reference

The supplied prototype photograph is the mechanical layout reference:
- Two analog joystick modules are placed on the right side, one above and one below the display area.
- Physical push-button groups are placed to the left of the display area, with additional buttons along the left edge.
- The display occupies the central horizontal area.

This document records physical placement only. It does not define button electrical polarity, matrix row/column order, joystick ADC channels, or GPIO assignments.

## Firmware constraints

- Keep the logical input model independent of physical GPIO numbers.
- Keep all target GPIO and ADC assignments unassigned until wiring is inspected and confirmed.
- Keep touch input disabled until the display's touch-controller IC and interface are positively identified.
- Do not initialize peripherals or flash firmware as part of compile-only CI.
- Treat the 480 x 320 landscape dimensions as the UI layout target; verify rotation, BGR/RGB order, offsets, and visible area on the actual panel before claiming display compatibility.

## Verification status

- Landscape mounting and central placement: owner-confirmed.
- Display electrical interface and panel-specific initialization: not hardware-verified.
- Touch controller identity and wiring: not confirmed; touch remains disabled.
- GPIO map and complete wiring: unassigned / not confirmed.
