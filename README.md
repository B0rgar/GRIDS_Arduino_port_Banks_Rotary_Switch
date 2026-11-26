# GRIDS Arduino Port — Banks & Rotary Switch

Separate feature-development copy of the pure port. The original repository is not modified.

## Bank order (A7 position values 0–7)

| Position | Bank | Status |
|---:|---|---|
| 0 | Original / stock | Original stock map |
| 1 | Liquid / ambient DnB | Pending import of the provided 25-node map |
| 2 | Jungle / breaks | Reserved |
| 3 | UK garage / 2-step | Reserved |
| 4 | Dub / steppers | Reserved |
| 5 | Trap / halftime | Reserved |
| 6 | Synthwave | Reserved |
| 7 | Euclidean | Original built-in mode |

A7 is a 10-bit ADC input. Use nearest-rung selection with centers at approximately 0, 146, 292, 439, 585, 731, 878, and 1023. Verify actual ladder readings on the hardware before relying on thresholds.

## Outputs

- D8: planned chaos-added-hit trigger (1 kΩ series resistor).
- D9: planned phrase pulse output (1 kΩ series resistor). Phrase length is intended to be configurable. The shift-register reset output already provides its existing bar/reset behavior.

**Status:** This repository currently contains the copied original sketch and the A7 quantization helper, but the selector is not yet integrated into the sketch and the DnB node data is not yet compiled into a bank. Do not upload this state expecting the rotary selector to work. Compile and bench-test the completed firmware before using it in a Eurorack module.
