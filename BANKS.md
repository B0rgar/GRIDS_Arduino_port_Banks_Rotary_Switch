# Pattern banks

Rotary position -> bank (A7). Every bank is a 5x5 map:

- **Y (Map Y knob)** picks the style row.
- **X (Map X knob)** goes from sparse (left) to busy (right).
- **Density knobs** thin or fill each part, as on stock Grids.
- Every pattern is **one bar**: 16th notes sit on the even steps (8 steps per
  quarter note), odd steps are 32nd notes (used for trap hat rolls).
- Accent outputs fire on values above 192. Where a row uses the hat accent it
  is an **open hat** (offbeat hats).

| Pos | Bank | Rows (Y = 0..4) |
|---:|---|---|
| 0 | Stock Grids | original map |
| 1 | Liquid / ambient DnB | liquid rollers, intelligent, broken beat, minimal, halftime |
| 2 | Jungle / breaks | Amen chops, Rolling jungle, Think break, Hardstep stomp, Ragga halftime |
| 3 | UK garage / 2-step | Classic 2-step, Skippy 2-step, Speed garage, Broken 2-step, Dubstep halftime |
| 4 | Dub / steppers | One-drop, Steppers, Rockers, Halftime dub, Digital dub |
| 5 | Trap / halftime | Classic trap, Atlanta bounce, Lo-fi halftime, Drill, Minimal trap |
| 6 | Synthwave | Classic 80s pop, Driving four-on-floor, Linn-drum syncopated, Half-time dark, Italo disco |
| 7 | Euclidean | original Euclidean mode |

## Flash budget

Each bank costs 2400 bytes; the Nano (old bootloader) has 30720 bytes. If the
IDE reports the sketch is too big, set the least-used banks to 0 in
`bank_config.h` (`GRIDS_ENABLE_*`). That rotary position then plays stock.
