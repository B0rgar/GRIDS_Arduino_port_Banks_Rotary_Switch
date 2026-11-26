#ifndef GRIDS_BANK_CONFIG_H_
#define GRIDS_BANK_CONFIG_H_

#include <stdint.h>

namespace grids {

// Hardware and feature contract for the bank-enabled project.
// This header deliberately does not enable or drive hardware by itself.
static const uint8_t kBankSelectorPin = 7;  // A7 on ATmega328P Nano
static const uint8_t kChaosOutputPin = 8;   // D8; add the board's 1 kΩ series resistor
static const uint8_t kPhraseOutputPin = 9;  // D9; add the board's 1 kΩ series resistor
static const uint8_t kBankCount = 8;
static const uint8_t kStockBankPosition = 1;
static const uint8_t kDnBBankPosition = 2;
static const uint8_t kEuclideanBankPosition = 8;

// D9 phrase-pulse interval, in bars. Set to 1 for a bar pulse; larger values
// create a longer phrase pulse. The existing shift-register reset/bar output
// remains independent and unchanged.
static const uint8_t kPhraseLengthBars = 4;

}  // namespace grids

#endif  // GRIDS_BANK_CONFIG_H_
