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

}  // namespace grids

#endif  // GRIDS_BANK_SELECTOR_H_
