# GRIDS Arduino Port — Banks & Rotary Switch

Enhanced, private-development copy of `GRIDS_Arduino_port`.

## Bank order (0–7)

0. Stock/Original
1. Liquid/Ambient DnB
2. Jungle/Breaks
3. UK Garage/2-Step
4. Dub/Steppers
5. Trap/Halftime
6. Synthwave
7. Euclidean

A7 uses midpoint buckets around the ideal rungs `n × 1023/7`. Banks 2–6 are reserved until their 25-node maps are supplied.

## Outputs

- D8: chaos-added-hit trigger (1 kΩ series resistor).
- D9: 4-bar phrase pulse (1 kΩ series resistor).
- Existing shift-register reset remains a bar pulse in clock-output mode.

## Sketch layout

Arduino sketch folder and entry file:

```text
GRIDS_Arduino_port_Banks_Rotary_Switch/
└── GRIDS_Arduino_port_Banks_Rotary_Switch.ino
```

Keep support files beside the entry file for Arduino IDE compilation.
