// Copyright 2011 Emilie Gillet.
//
// Author: Emilie Gillet (emilie.o.gillet@gmail.com)
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// Pattern generator.

#ifndef GRIDS_PATTERN_GENERATOR_H_
#define GRIDS_PATTERN_GENERATOR_H_

#include <string.h>
#include "avrlib_compat.h"
#include "bank_config.h"
#include <avr/pgmspace.h>
#include <stdint.h>

namespace grids {

const uint8_t kNumParts = 3;
const uint8_t kPulsesPerStep = 3;
const uint8_t kStepsPerPattern = 32;
const uint8_t kPulseDuration = 8;

struct DrumsSettings {
  uint8_t x;
  uint8_t y;
  uint8_t randomness;
};

struct PatternGeneratorSettings {
  union Options {
    DrumsSettings drums;
    uint8_t euclidean_length[kNumParts];
  } options;
  uint8_t density[kNumParts];
};

enum OutputMode { OUTPUT_MODE_EUCLIDEAN, OUTPUT_MODE_DRUMS };
enum ClockResolution {
  CLOCK_RESOLUTION_4_PPQN,
  CLOCK_RESOLUTION_8_PPQN,
  CLOCK_RESOLUTION_24_PPQN,
  CLOCK_RESOLUTION_LAST
};
// Extra outputs on D8 (PB0) and D9 (PB1).
enum AuxBits { AUX_CHAOS = 1, AUX_PHRASE = 2 };

enum OutputBits {
  OUTPUT_BIT_COMMON = 0x08,
  OUTPUT_BIT_CLOCK = 0x10,
  OUTPUT_BIT_RESET = 0x20
};

struct Options {
  ClockResolution clock_resolution;
  OutputMode output_mode;
  bool output_clock;
  bool tap_tempo;
  bool gate_mode;
  bool swing;

  uint8_t pack() const {
    uint8_t byte = clock_resolution;
    if (!swing) byte |= 0x08;
    if (tap_tempo) byte |= 0x10;
    if (output_clock) byte |= 0x20;
    if (output_mode == OUTPUT_MODE_DRUMS) byte |= 0x40;
    if (!gate_mode) byte |= 0x80;
    return byte;
  }

  void unpack(uint8_t byte) {
    tap_tempo = byte & 0x10;
    output_clock = byte & 0x20;
    output_mode = byte & 0x40 ? OUTPUT_MODE_DRUMS : OUTPUT_MODE_EUCLIDEAN;
    gate_mode = !(byte & 0x80);
    swing = !(byte & 0x08);
    clock_resolution = static_cast<ClockResolution>(byte & 0x7);
    if (clock_resolution >= CLOCK_RESOLUTION_24_PPQN) {
      clock_resolution = CLOCK_RESOLUTION_24_PPQN;
    }
  }
};

class PatternGenerator {
 public:
  PatternGenerator() { }
  ~PatternGenerator() { }

  static inline void Init() { LoadSettings(); Reset(); }
  static inline void Reset() {
    step_ = 0;
    pulse_ = 0;
    bar_count_ = 0;
    bar_counted_ = false;
    memset(euclidean_step_, 0, sizeof(euclidean_step_));
  }
  static inline void Retrigger() { Evaluate(); }
  static inline void TickClock(uint8_t num_pulses) {
    Evaluate();
    beat_ = (step_ & 0x7) == 0;
    first_beat_ = step_ == 0;
    pulse_ += num_pulses;
    while (pulse_ >= kPulsesPerStep) {
      pulse_ -= kPulsesPerStep;
      if (!(step_ & 1)) {
        for (uint8_t i = 0; i < kNumParts; ++i) ++euclidean_step_[i];
      }
      ++step_;
    }
    if (step_ >= kStepsPerPattern) step_ -= kStepsPerPattern;
  }

  static inline uint8_t state() { return state_; }
  static inline uint8_t aux_state() { return aux_state_; }
  static inline uint8_t step() { return step_; }
  static inline bool swing() { return options_.swing; }
  static int8_t swing_amount();
  static inline bool output_clock() { return options_.output_clock; }
  static inline bool tap_tempo() { return options_.tap_tempo; }
  static inline bool gate_mode() { return options_.gate_mode; }
  static inline OutputMode output_mode() {
    return bank_ == BANK_EUCLIDEAN ? OUTPUT_MODE_EUCLIDEAN : options_.output_mode;
  }
  static inline ClockResolution clock_resolution() { return options_.clock_resolution; }
  static inline uint8_t bank() { return bank_; }
  static inline void set_bank(uint8_t bank) {
    bank_ = bank < BANK_COUNT ? bank : BANK_STOCK;
  }

  static void set_swing(uint8_t value) { options_.swing = value; }
  static void set_output_clock(uint8_t value) { options_.output_clock = value; }
  static void set_tap_tempo(uint8_t value) { options_.tap_tempo = value; }
  static void set_output_mode(uint8_t value) {
    options_.output_mode = static_cast<OutputMode>(value);
  }
  static void set_clock_resolution(uint8_t value) {
    if (value >= CLOCK_RESOLUTION_24_PPQN) value = CLOCK_RESOLUTION_24_PPQN;
    options_.clock_resolution = static_cast<ClockResolution>(value);
  }
  static void set_gate_mode(bool gate_mode) { options_.gate_mode = gate_mode; }

  static inline void IncrementPulseCounter() {
    ++pulse_duration_counter_;
    if (pulse_duration_counter_ >= kPulseDuration && !options_.gate_mode) {
      state_ = 0;
      aux_state_ = 0;
    }
  }
  static inline void ClockFallingEdge() {
    if (options_.gate_mode) {
      state_ = 0;
      aux_state_ = 0;
    }
  }
  static inline PatternGeneratorSettings* mutable_settings() { return &settings_; }
  static bool on_first_beat() { return first_beat_; }
  static bool on_beat() { return beat_; }
  static bool factory_testing() { return factory_testing_ < 5; }
  static void SaveSettings();
  static inline uint8_t led_pattern() {
    uint8_t result = 0;
    if (state_ & 1) result |= LED_BD;
    if (state_ & 2) result |= LED_SD;
    if (state_ & 4) result |= LED_HH;
    return result;
  }

 private:
  static void LoadSettings();
  static void Evaluate();
  static void EvaluateEuclidean();
  static void EvaluateDrums();
  static void UpdatePhrase();
  static uint8_t ReadDrumMap(uint8_t step, uint8_t instrument, uint8_t x, uint8_t y);

  static Options options_;
  static volatile uint8_t bank_;
  static uint8_t pulse_;
  static uint8_t step_;
  static uint8_t euclidean_step_[kNumParts];
  static bool first_beat_;
  static bool beat_;
  static uint8_t state_;
  static uint8_t aux_state_;
  static uint8_t bar_count_;
  static bool bar_counted_;
  static uint8_t part_perturbation_[kNumParts];
  static uint8_t pulse_duration_counter_;
  static uint8_t factory_testing_;
  static PatternGeneratorSettings settings_;
  DISALLOW_COPY_AND_ASSIGN(PatternGenerator);
};

extern PatternGenerator pattern_generator;

}  // namespace grids

#endif  // GRIDS_PATTERN_GENERATOR_H_
