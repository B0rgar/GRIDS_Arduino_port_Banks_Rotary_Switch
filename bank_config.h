#ifndef GRIDS_BANK_CONFIG_H_
#define GRIDS_BANK_CONFIG_H_

#include <stdint.h>

// Flash budget: every bank costs 2400 bytes and the Nano (old bootloader) has
// 30720 bytes in total. If the IDE says the sketch is too big, set the banks
// you use least to 0. That position then plays the stock bank instead.
#ifndef GRIDS_ENABLE_DNB
#define GRIDS_ENABLE_DNB 1
#endif
#ifndef GRIDS_ENABLE_JUNGLE
#define GRIDS_ENABLE_JUNGLE 1
#endif
#ifndef GRIDS_ENABLE_UK_GARAGE
#define GRIDS_ENABLE_UK_GARAGE 1
#endif
#ifndef GRIDS_ENABLE_DUB
#define GRIDS_ENABLE_DUB 1
#endif
#ifndef GRIDS_ENABLE_TRAP
#define GRIDS_ENABLE_TRAP 1
#endif
#ifndef GRIDS_ENABLE_SYNTHWAVE
#define GRIDS_ENABLE_SYNTHWAVE 1
#endif

namespace grids {

enum PatternBank {
  BANK_STOCK = 0,
  BANK_DNB = 1,
  BANK_JUNGLE = 2,
  BANK_UK_GARAGE = 3,
  BANK_DUB = 4,
  BANK_TRAP = 5,
  BANK_SYNTHWAVE = 6,
  BANK_EUCLIDEAN = 7,
  BANK_COUNT = 8
};

static const uint8_t kBankSelectorPin = 7;  // A7
static const uint8_t kChaosOutputPin = 8;   // D8
static const uint8_t kPhraseOutputPin = 9;  // D9

// ADC_1023 / 7 ideal first position plus three possible ladder conventions.
// Midpoint rounding is used in code rather than exact threshold equality.
static const uint16_t kBankRungs[BANK_COUNT] = {
  0,
  146,
  292,
  439,
  585,
  731,
  878,
  1023
};

// D9 phrase pulse: fires on the first bar of every N bars (1 = every bar).
static const uint8_t kPhraseLengthBars = 4;

// D8 chaos-added hits: which parts can contribute (bit 0 = BD, 1 = SD, 2 = HH).
static const uint8_t kChaosPartsMask = 0x07;

// After a bank change the bank number (1..8, binary on HH, SD, BD, CLOCK LEDs)
// is shown for this many timer ticks (~8064 ticks per second).
static const uint16_t kBankFlashTicks = 8000;

}  // namespace grids

#endif  // GRIDS_BANK_CONFIG_H_
