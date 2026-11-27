// Copyright 2011 Emilie Gillet.
// Licensed under the GNU General Public License, version 3 or later.

#include "pattern_generator.h"
#include "resources.h"
#include "DnB_patterns.h"
#include "bank_maps.h"
#include "avrlib_compat.h"
#include <avr/eeprom.h>
#include <avr/pgmspace.h>

namespace avrlib { uint16_t Random::state_ = 1; }

namespace grids {
using namespace avrlib;

Options PatternGenerator::options_;
volatile uint8_t PatternGenerator::bank_ = BANK_STOCK;
uint8_t PatternGenerator::pulse_;
uint8_t PatternGenerator::step_;
bool PatternGenerator::first_beat_;
bool PatternGenerator::beat_;
uint8_t PatternGenerator::euclidean_step_[kNumParts];
uint8_t PatternGenerator::state_;
uint8_t PatternGenerator::aux_state_;
uint8_t PatternGenerator::bar_count_;
bool PatternGenerator::bar_counted_;
uint8_t PatternGenerator::pulse_duration_counter_;
uint8_t PatternGenerator::part_perturbation_[kNumParts];
PatternGeneratorSettings PatternGenerator::settings_;
uint8_t PatternGenerator::factory_testing_;
PatternGenerator pattern_generator;

// Stock resources use their original Grids map. DnB nodes are indexed by
// their labelled X/Y coordinates: map[x][y] = DnB_node_(y * 5 + x).
static const prog_uint8_t* const stock_drum_map[5][5] PROGMEM = {
  { node_10, node_8, node_0, node_9, node_11 },
  { node_15, node_7, node_13, node_12, node_6 },
  { node_18, node_14, node_4, node_5, node_3 },
  { node_23, node_16, node_21, node_1, node_2 },
  { node_24, node_19, node_17, node_20, node_22 },
};

#if GRIDS_ENABLE_DNB
static const prog_uint8_t* const dnb_drum_map[5][5] PROGMEM = {
  { DnB_node_0, DnB_node_5, DnB_node_10, DnB_node_15, DnB_node_20 },
  { DnB_node_1, DnB_node_6, DnB_node_11, DnB_node_16, DnB_node_21 },
  { DnB_node_2, DnB_node_7, DnB_node_12, DnB_node_17, DnB_node_22 },
  { DnB_node_3, DnB_node_8, DnB_node_13, DnB_node_18, DnB_node_23 },
  { DnB_node_4, DnB_node_9, DnB_node_14, DnB_node_19, DnB_node_24 },
};
#endif

// One drum map per bank, indexed by PatternBank. BANK_EUCLIDEAN has no drum
// map (Euclidean mode); its slot is never read but must exist.
static const prog_uint8_t* const (* const kBankMaps[BANK_COUNT])[5] = {
  stock_drum_map,  // BANK_STOCK
#if GRIDS_ENABLE_DNB
  dnb_drum_map,  // BANK_DNB
#else
  stock_drum_map,
#endif
#if GRIDS_ENABLE_JUNGLE
  jungle_drum_map,  // BANK_JUNGLE
#else
  stock_drum_map,
#endif
#if GRIDS_ENABLE_UK_GARAGE
  uk_garage_drum_map,  // BANK_UK_GARAGE
#else
  stock_drum_map,
#endif
#if GRIDS_ENABLE_DUB
  dub_drum_map,  // BANK_DUB
#else
  stock_drum_map,
#endif
#if GRIDS_ENABLE_TRAP
  trap_drum_map,  // BANK_TRAP
#else
  stock_drum_map,
#endif
#if GRIDS_ENABLE_SYNTHWAVE
  synthwave_drum_map,  // BANK_SYNTHWAVE
#else
  stock_drum_map,
#endif
  stock_drum_map,  // BANK_EUCLIDEAN (unused: Euclidean mode)
};

static const prog_uint8_t* ReadMapNode(const prog_uint8_t* const map[5][5], uint8_t x, uint8_t y) {
  const prog_uint8_t* node;
  memcpy_P(&node, &map[x][y], sizeof(node));
  return node;
}

uint8_t PatternGenerator::ReadDrumMap(uint8_t step, uint8_t instrument, uint8_t x, uint8_t y) {
  uint8_t i = x >> 6;
  uint8_t j = y >> 6;
  const prog_uint8_t* const (*map)[5] = kBankMaps[bank_ < BANK_COUNT ? bank_ : 0];
  const prog_uint8_t* a_map = ReadMapNode(map, i, j);
  const prog_uint8_t* b_map = ReadMapNode(map, i + 1, j);
  const prog_uint8_t* c_map = ReadMapNode(map, i, j + 1);
  const prog_uint8_t* d_map = ReadMapNode(map, i + 1, j + 1);
  uint8_t offset = (instrument * kStepsPerPattern) + step;
  uint8_t a = pgm_read_byte(a_map + offset);
  uint8_t b = pgm_read_byte(b_map + offset);
  uint8_t c = pgm_read_byte(c_map + offset);
  uint8_t d = pgm_read_byte(d_map + offset);
  return U8Mix(U8Mix(a, b, x << 2), U8Mix(c, d, x << 2), y << 2);
}

void PatternGenerator::EvaluateDrums() {
  if (step_ == 0) {
    for (uint8_t i = 0; i < kNumParts; ++i) {
      uint8_t randomness = options_.swing ? 0 : settings_.options.drums.randomness >> 2;
      part_perturbation_[i] = U8U8MulShift8(Random::GetByte(), randomness);
    }
  }
  uint8_t instrument_mask = 1;
  uint8_t x = settings_.options.drums.x;
  uint8_t y = settings_.options.drums.y;
  uint8_t accent_bits = 0;
  for (uint8_t i = 0; i < kNumParts; ++i) {
    uint8_t level = ReadDrumMap(step_, i, x, y);
    const uint8_t base_level = level;  // before the Randomness knob
    if (level < 255 - part_perturbation_[i]) level += part_perturbation_[i];
    else level = 255;
    uint8_t threshold = ~settings_.density[i];
    if (level > threshold) {
      if (level > 192) accent_bits |= instrument_mask;
      state_ |= instrument_mask;
      // A hit that exists only because of Randomness -> D8.
      if (base_level <= threshold && (kChaosPartsMask & instrument_mask)) {
        aux_state_ |= AUX_CHAOS;
      }
    }
    instrument_mask <<= 1;
  }
  if (output_clock()) {
    state_ |= accent_bits ? OUTPUT_BIT_COMMON : 0;
    state_ |= step_ == 0 ? OUTPUT_BIT_RESET : 0;
  } else {
    state_ |= accent_bits << 3;
  }
}

void PatternGenerator::EvaluateEuclidean() {
  if (step_ & 1) return;
  uint8_t instrument_mask = 1;
  uint8_t reset_bits = 0;
  for (uint8_t i = 0; i < kNumParts; ++i) {
    uint8_t length = (settings_.options.euclidean_length[i] >> 3) + 1;
    uint8_t density = settings_.density[i] >> 3;
    uint16_t address = U8U8Mul(length - 1, 32) + density;
    while (euclidean_step_[i] >= length) euclidean_step_[i] -= length;
    uint32_t step_mask = 1L << static_cast<uint32_t>(euclidean_step_[i]);
    uint32_t pattern_bits = pgm_read_dword(lut_res_euclidean + address);
    if (pattern_bits & step_mask) state_ |= instrument_mask;
    if (euclidean_step_[i] == 0) reset_bits |= instrument_mask;
    instrument_mask <<= 1;
  }
  if (output_clock()) {
    state_ |= reset_bits ? OUTPUT_BIT_COMMON : 0;
    state_ |= (reset_bits == 0x07) ? OUTPUT_BIT_RESET : 0;
  } else {
    state_ |= reset_bits << 3;
  }
}

void PatternGenerator::LoadSettings() {
  options_.unpack(eeprom_read_byte(NULL));
  factory_testing_ = eeprom_read_byte((uint8_t*)(1)) + 1;
}

void PatternGenerator::SaveSettings() {
  eeprom_write_byte(NULL, options_.pack());
  ++factory_testing_;
  if (factory_testing_ >= 5) factory_testing_ = 5;
  eeprom_write_byte((uint8_t*)(1), factory_testing_);
}

void PatternGenerator::UpdatePhrase() {
  // D9: pulse on step 0 of the first bar of every kPhraseLengthBars bars.
  const uint8_t n = kPhraseLengthBars ? kPhraseLengthBars : 1;
  if (step_ == 0) {
    if (!bar_counted_) {  // Evaluate can run twice on step 0 (Retrigger)
      bar_counted_ = true;
      ++bar_count_;
      if (bar_count_ > n) bar_count_ = 1;
    }
    if (bar_count_ == 1) aux_state_ |= AUX_PHRASE;
  } else {
    bar_counted_ = false;
  }
}

void PatternGenerator::Evaluate() {
  state_ = 0;
  aux_state_ = 0;
  pulse_duration_counter_ = 0;
  Random::Update();
  state_ |= 0x40;
  state_ |= Random::state() & 0x80;
  if (output_clock()) state_ |= OUTPUT_BIT_CLOCK;
  if (pulse_ != 0) return;
  UpdatePhrase();
  if (bank_ == BANK_EUCLIDEAN || options_.output_mode == OUTPUT_MODE_EUCLIDEAN) {
    EvaluateEuclidean();
  } else {
    EvaluateDrums();
  }
}

int8_t PatternGenerator::swing_amount() {
  if (options_.swing && output_mode() == OUTPUT_MODE_DRUMS) {
    int8_t value = U8U8MulShift8(settings_.options.drums.randomness, 43);
    return (!(step_ & 2)) ? value : -value;
  }
  return 0;
}

}  // namespace grids
