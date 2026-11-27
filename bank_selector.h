#ifndef GRIDS_BANK_SELECTOR_H_
#define GRIDS_BANK_SELECTOR_H_

#include <Arduino.h>
#include "bank_config.h"

namespace grids {

// Convert the 10-bit A7 ADC reading to the nearest of eight evenly spaced
// ladder positions. Rounded quantization gives boundaries halfway between
// the nominal 0, 146, 292, 439, 585, 731, 878, and 1023 readings.
static inline uint8_t ReadBankPosition(uint16_t adc) {
  if (adc > 1023) adc = 1023;
  uint16_t bank = (uint16_t)(((uint32_t)adc * 7 + 511) / 1023);
  return bank < BANK_COUNT ? (uint8_t)bank : BANK_EUCLIDEAN;
}

// Nominal ADC reading of ladder position n.
static inline uint16_t BankRungCentre(uint8_t n) {
  return ((uint32_t)n * 1023 + (BANK_COUNT - 1) / 2) / (BANK_COUNT - 1);
}

// Debounced selector. A reading only counts when it sits close to a rung
// (the wiper is not between contacts) and stays on that rung for a few polls
// in a row. Anything else keeps the previous bank.
class BankSelector {
 public:
  void Init(uint16_t adc) {
    position_ = ReadBankPosition(adc);
    candidate_ = position_;
    stable_ = kStableReads;
  }

  uint8_t Update(uint16_t adc) {
    uint8_t candidate = ReadBankPosition(adc);
    int16_t distance = (int16_t)adc - (int16_t)BankRungCentre(candidate);
    if (distance < 0) distance = -distance;
    if (distance > kWindow) {  // between contacts / noise: ignore
      stable_ = 0;
      return position_;
    }
    if (candidate == candidate_) {
      if (stable_ < kStableReads) ++stable_;
    } else {
      candidate_ = candidate;
      stable_ = 1;
    }
    if (stable_ >= kStableReads) position_ = candidate_;
    return position_;
  }

  uint8_t position() const { return position_; }

 private:
  static const int16_t kWindow = 1023 / (BANK_COUNT - 1) / 4;  // ~36 counts
  static const uint8_t kStableReads = 4;                       // 4 polls = ~80 ms
  uint8_t position_;
  uint8_t candidate_;
  uint8_t stable_;
};

}  // namespace grids

#endif  // GRIDS_BANK_SELECTOR_H_
