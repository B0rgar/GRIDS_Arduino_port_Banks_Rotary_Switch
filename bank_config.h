#ifndef GRIDS_BANK_CONFIG_H_
#define GRIDS_BANK_CONFIG_H_

#include <stdint.h>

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

static const uint8_t kPhraseLengthBars = 4;

}  // namespace grids

#endif  // GRIDS_BANK_CONFIG_H_
