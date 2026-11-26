# GRIDS Arduino port — banks and rotary switch

This is the separate feature-development copy of [B0rgar/GRIDS_Arduino_port](https://github.com/B0rgar/GRIDS_Arduino_port). The original repository remains untouched.

## Project status

This repository is being assembled. The enhanced firmware is **not yet ready to compile or flash**: the original port source files still need to be copied here, and the bank selector/output changes need to be integrated and tested.

Planned changes:

- A 8-position resistor-ladder selector on A7: position 1 stock patterns, position 2 DnB, positions 3–7 reserved, position 8 built-in Euclidean mode.
- D8 chaos-added-hit trigger output and D9 configurable phrase pulse output.
- Preserve the original pure port as the baseline and make changes only in this repository.

## Hardware notes

The project targets the tested MIAW GRIS / Arduino Nano setup (ATmega328P at 16 MHz, Old Bootloader). D8 and D9 are confirmed unused on this board, with 1 kΩ series resistors on the outputs. A7 is read as an analog voltage from the rotary resistor ladder.

The existing shift-register reset output already provides a bar pulse when clock-output mode is enabled. D9 is therefore intended for a phrase pulse, not a duplicate bar pulse. Phrase length and selector voltage thresholds must be verified against the actual resistor ladder before use.

## Next steps

1. Copy the original sketch, support headers, pattern generator, and stock resources into this repository.
2. Add the provided DnB 5×5 node map as a separate bank resource file and correct its declarations for AVR/PROGMEM compilation.
3. Integrate and review bank selection and D8/D9 output timing.
4. Compile for the Nano and bench-test before connecting to Eurorack.
