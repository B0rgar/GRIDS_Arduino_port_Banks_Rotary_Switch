# GRIDS Arduino port: pattern banks and rotary selector

Mutable Instruments **Grids** for an **Arduino Nano** (ATmega328P at 16 MHz), built and flashed entirely from the Arduino IDE. It targets the MIAW Grids / Gris module (socketed Nano, pin compatible with the original Grids).

On top of a faithful port of the original firmware it adds:

- **Eight pattern banks** chosen with an 8-position rotary switch on **A7**: stock Grids, liquid/ambient DnB, jungle, UK garage, dub, trap, synthwave and Euclidean mode.
- **LED bank display**: after you turn the rotary, the LEDs show the bank number in binary for about a second.
- **D8 chaos output**: a trigger that fires only on hits added by the Randomness knob.
- **D9 phrase pulse**: a pulse on the first bar of every N bars (default 4).

Stock behaviour is untouched when bank 0 is selected.

## Banks

The rotary has 8 positions (0 to 7). On the drum banks, **Y** picks the style row and **X** goes from sparse (left) to busy (right). The Density knobs work as on stock Grids.

| Pos | Bank | LEDs lit | Style rows (Y = 0 to 4) |
|---:|---|---|---|
| 0 | Stock Grids | HH | original map |
| 1 | Liquid / ambient DnB | SD | liquid rollers, intelligent, broken beat, minimal, ambient halftime |
| 2 | Jungle / breaks | HH + SD | Amen chops, rolling jungle, think break, hardstep stomp, ragga halftime |
| 3 | UK garage | BD | classic 2-step, skippy 2-step, speed garage, broken 2-step, dubstep halftime |
| 4 | Dub | BD + HH | one-drop, steppers, rockers, halftime dub, digital dub |
| 5 | Trap | BD + SD | classic trap, Atlanta bounce, lo-fi halftime, drill, minimal trap |
| 6 | Synthwave | BD + SD + HH | classic 80s pop, driving four-on-floor, Linn-drum syncopated, half-time dark, Italo disco |
| 7 | Euclidean | clock | original Euclidean mode |

LED code: HH = 1, SD = 2, BD = 4, clock = 8, showing *position + 1*.

Where a row uses offbeat open hats (UK garage, synthwave and some others), they sit on the **HH accent output**, so you can patch it to an open hat voice. The trap rows use 32nd-note hat rolls.

See `BANKS.md` for more on each bank.

## Using it

- **Clock:** set the Grids clock resolution to match your source. A 16th-note clock is **4 PPQN**. Each pattern is exactly one bar: 32 steps, 8 steps per quarter note, 16th notes on the even steps.
- **Density:** high-value hits play at almost any setting; ghost notes and hats fade in as you turn it up.
- **Randomness:** adds hits that would not normally play. **D8** pulses on exactly those hits (silent in Euclidean mode and when swing is on).
- **D9:** pulses on the first bar of every `kPhraseLengthBars` bars. Set it to 1 for a pulse on every bar.
- **Tempo:** the Tempo knob runs the internal clock. Turn it fully counter-clockwise to follow the external clock on the clock jack.
- **Settings menu (as on stock):** long-press the button (about 0.6 s), then move a knob. BD density sets the clock resolution (4 / 8 / 24 PPQN), SD density toggles tap tempo, HH density toggles swing, X sets the output mode, Y sets gate/trigger mode and Randomness toggles the clock output. Long-press again to save to EEPROM. Keep the output mode on drums: the rotary selects Euclidean mode on position 7.
- A blank Nano starts with 4 PPQN, no tap tempo, no swing, drums mode, accents on the accent outputs and trigger (not gate) mode.

## Hardware

Pin map (from the original `grids/hardware_config.h`):

| Function | Pin |
|---|---|
| Clock input | D1 |
| Reset input | D2 |
| Tap / reset button | D3 |
| LEDs: clock, HH, SD, BD | D4, D5, D6, D7 |
| Shift register (triggers): latch, data, clock | D10, D11, D13 |
| X, Y, Randomness, BD / SD / HH density | A0 to A5 |
| Tempo | A6 |
| **Bank rotary (new)** | **A7** |
| **Chaos output (new)** | **D8** |
| **Phrase pulse output (new)** | **D9** |

**Rotary switch:** a ladder of equal resistors (1 kΩ each) in series between GND and 5 V, one tap per position, wiper to A7. Position 0 reads about 0 V and position 7 about 5 V, which is roughly 0, 146, 292, 439, 585, 731, 878 and 1023 on the 10-bit ADC. The selector only accepts a position when the reading is close to a rung and stays there for a few polls, so the wiper passing between contacts does not change the bank.

**D8 and D9:** 5 V logic outputs. Use a 1 kΩ series resistor to each jack. Both pins are unused on the original hardware, but check your own board before connecting anything.

**The Arduino:** it is socketed. Remove it from the module before flashing, since D0 and D1 are shared with the USB serial lines.

## Building and flashing

1. Install the Arduino IDE and open `GRIDS_Arduino_port_Banks_Rotary_Switch.ino`. Keep all files in the same folder.
2. Tools → Board: **Arduino Nano**. Tools → Processor: **ATmega328P (Old Bootloader)** (57600 baud). Pick the right COM port.
3. Upload.

With all eight banks the sketch is about 27.2 KB, 88% of the 30,720 bytes available. If you add code and the IDE reports the sketch is too big, set the banks you use least to `0` in `bank_config.h`:

```cpp
#define GRIDS_ENABLE_JUNGLE 0
```

Each bank is 2,400 bytes. That rotary position then plays the stock bank.

## Options (`bank_config.h`)

| Setting | Meaning |
|---|---|
| `GRIDS_ENABLE_*` | include or drop a bank to save flash |
| `kPhraseLengthBars` | D9 pulses on the first bar of every N bars |
| `kChaosPartsMask` | which parts feed D8 (bit 0 = BD, 1 = SD, 2 = HH) |
| `kBankFlashTicks` | how long the bank number stays on the LEDs |

## Editing patterns

Each bank lives in its own file (`DnB_patterns.cpp`, `Jungle_patterns.cpp`, `UKGarage_patterns.cpp`, `Dub_patterns.cpp`, `Trap_patterns.cpp`, `Synthwave_patterns.cpp`; the stock bank is in `resources.cpp`). A bank is 25 nodes on a 5x5 map.

- Each node is **96 bytes**: 32 steps each for BD, SD and HH.
- A value is a threshold from 0 to 255. A step plays when its value is above (255 minus the Density setting), so high values play even at low Density.
- Values above 192 also fire the accent output.
- **32 steps = one bar.** 16th notes are the even steps. Odd steps are 32nd notes.
- Node `k = y * 5 + x`, and the map is indexed `[x][y]`.
- Neighbouring nodes are blended, so keep the core hits in the same places across a row to get smooth morphs.

The per-bank maps are listed in `bank_maps.h` and wired up in `pattern_generator.cpp`.

## Files

| File | Purpose |
|---|---|
| `GRIDS_Arduino_port_Banks_Rotary_Switch.ino` | main sketch: timer interrupt, clock and reset handling, shift register, LEDs, pot scanning, rotary |
| `pattern_generator.cpp/.h` | the Grids pattern generator, plus banks, D8 and D9 |
| `bank_config.h` | bank list, switches and options |
| `bank_selector.h` | debounced rotary selector |
| `bank_maps.h` | declarations of the per-bank maps |
| `*_patterns.cpp` | pattern data for each bank |
| `resources.cpp/.h` | the Euclidean lookup table and the stock nodes |
| `avrlib_compat.h` | small replacements for the avrlib parts the original used |

## Limitations

- **MIDI input is not ported.** D0 is free.
- The internal clock replaces the original `clock.h`. It reproduces tempo, tap tempo and swing, but it is not byte-identical to the original.
- No automated test runs on real hardware. The pattern timing and the extra outputs were checked in a host-side simulation, and the sketch has been run on a module by the author.

## Credits and licence

This is a derived work of **Mutable Instruments Grids** by Emilie Gillet ([pichenettes/eurorack](https://github.com/pichenettes/eurorack/tree/master/grids)). It is released under the **GNU General Public License, version 3 or later**, and keeps the original copyright notices in the source files. Include the GPL-3.0 licence text as `LICENSE` in this repository.

The additional banks, rotary selector and extra outputs were developed with AI assistance (Claude, GitHub Copilot).
