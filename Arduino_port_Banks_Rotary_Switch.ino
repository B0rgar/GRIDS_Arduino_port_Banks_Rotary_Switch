// GRIDS_Arduino_port: Mutable Instruments Grids on an Arduino Nano
// Tested on MIAW GRIS board.
// (ATmega328P @ 16 MHz, upload with "Old Bootloader").
//
// A port of grids/grids.cc keeping its structure: a Timer2 interrupt at
// ~8 kHz handles the clock/reset inputs, the tap button, the trigger shift
// register and the LEDs; the main loop scans the pots.
//
// Pin map (from grids/hardware_config.h, "pin compatible" Grids/Gris):
//   D0  : free (original: MIDI in; MIDI is NOT ported here)
//   D1  : clock input      (active-low, as in the original)
//   D2  : reset input      (active-low)
//   D3  : tap / reset button (pressed = low)
//   D4  : clock LED   D5 : HH LED   D6 : SD LED   D7 : BD LED
//   D10 : shift-register latch, D11 : data (MOSI), D13 : shift clock
//   A0..A5 : X, Y, randomness, BD density, SD density, HH density
//   A6  : tempo
//   A7  : free
//
// FLASHING: D0/D1 are the Nano's USB serial pins. Flash with the module
// powered off / nothing patched into the clock jack.

#include <Arduino.h>
#include <SPI.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>

#include "pattern_generator.h"

using namespace grids;

// ----------------------------------------------------------------------------
// HARDWARE
// ----------------------------------------------------------------------------

const uint8_t kInputClock = 2;   // PIND bit 1
const uint8_t kInputReset = 4;   // PIND bit 2
const uint8_t kInputButton = 8;  // PIND bit 3
const uint8_t kLatchPin = 10;

enum AdcChannel {
  ADC_CHANNEL_X_CV,
  ADC_CHANNEL_Y_CV,
  ADC_CHANNEL_RANDOMNESS_CV,
  ADC_CHANNEL_BD_DENSITY_CV,
  ADC_CHANNEL_SD_DENSITY_CV,
  ADC_CHANNEL_HH_DENSITY_CV,
  ADC_CHANNEL_TEMPO,
  ADC_CHANNEL_LAST
};

// Same update rate as the original: F_CPU / 32 / 62 = ~8 kHz at 16 MHz.
const uint8_t kUpdatePeriod = F_CPU / 32 / 8000;

static inline uint8_t ReadAdc8(uint8_t channel) {
  return analogRead(A0 + channel) >> 2;
}

// ----------------------------------------------------------------------------
// INTERNAL CLOCK (replaces grids/clock.h, which is not in the Arduino port)
// ----------------------------------------------------------------------------

class InternalClock {
 public:
  void Init() {
    phase_ = 0;
    inc_ = 1;
    hold_ = 0;
    bpm_ = 120;
    locked_ = false;
    high_ = false;
    rising_ = false;
    falling_ = false;
  }

  // Edge rate = bpm/60 * PPQN of the selected input resolution.
  void Update(uint16_t bpm, ClockResolution resolution) {
    static const uint8_t ppqn[3] = { 4, 8, 24 };
    uint64_t num = (uint64_t)bpm * ppqn[resolution];
    uint32_t inc = (uint32_t)(((num << 32) * ((uint64_t)kUpdatePeriod * 32)) /
                              (60ULL * F_CPU));
    uint8_t sreg = SREG;
    cli();
    bpm_ = bpm;
    inc_ = inc ? inc : 1;
    SREG = sreg;
  }

  // Called once per timer interrupt.
  void Tick() {
    rising_ = false;
    falling_ = false;
    if (hold_) {  // swing: delay the next edge
      --hold_;
      return;
    }
    uint32_t p = phase_ + inc_;
    if (p < phase_) {
      rising_ = true;
      high_ = true;
    } else if (high_ && p >= 0x80000000UL) {
      falling_ = true;
      high_ = false;
    }
    phase_ = p;
  }

  // Shift the next edge: positive = later, negative = earlier (max ~16%).
  void Shift(int8_t amount) {
    if (amount > 0) {
      hold_ = ((uint32_t)amount << 24) / inc_;
    } else if (amount < 0) {
      phase_ += (uint32_t)(-(int16_t)amount) << 24;
    }
  }

  void Reset() {
    phase_ = 0xFFFFFFFFUL;  // next Tick() produces an edge
    hold_ = 0;
    high_ = false;
  }

  bool raising_edge() const { return rising_; }
  bool past_falling_edge() const { return falling_; }
  uint16_t bpm() const { return bpm_; }
  bool locked() const { return locked_; }
  void Lock() { locked_ = true; }
  void Unlock() { locked_ = false; }

 private:
  volatile uint32_t phase_;
  volatile uint32_t inc_;
  volatile uint32_t hold_;
  volatile uint16_t bpm_;
  volatile bool locked_;
  bool high_;
  bool rising_;
  bool falling_;
};

InternalClock internal_clock;

// ----------------------------------------------------------------------------
// STATE
// ----------------------------------------------------------------------------

enum Parameter {
  PARAMETER_NONE,
  PARAMETER_WAITING,
  PARAMETER_CLOCK_RESOLUTION,
  PARAMETER_TAP_TEMPO,
  PARAMETER_SWING,
  PARAMETER_GATE_MODE,
  PARAMETER_OUTPUT_MODE,
  PARAMETER_CLOCK_OUTPUT
};

uint32_t tap_duration = 0;
uint8_t led_pattern = 0;
uint8_t led_off_timer = 0;
int8_t swing_amount = 0;

volatile Parameter parameter = PARAMETER_NONE;
volatile bool long_press_detected = false;

// ----------------------------------------------------------------------------
// INTERRUPT-SIDE HELPERS
// ----------------------------------------------------------------------------

static inline void UpdateLeds() {
  uint8_t pattern;
  if (parameter == PARAMETER_NONE) {
    if (led_off_timer) {
      --led_off_timer;
      if (!led_off_timer) {
        led_pattern = 0;
      }
    }
    pattern = led_pattern;
    if (pattern_generator.tap_tempo()) {
      if (pattern_generator.on_beat()) {
        pattern |= LED_CLOCK;
      }
    } else {
      if (pattern_generator.on_first_beat()) {
        pattern |= LED_CLOCK;
      }
    }
  } else {
    pattern = LED_CLOCK;
    switch (parameter) {
      case PARAMETER_CLOCK_RESOLUTION:
        pattern |= LED_BD >> pattern_generator.clock_resolution();
        break;
      case PARAMETER_CLOCK_OUTPUT:
        if (pattern_generator.output_clock()) pattern |= LED_ALL;
        break;
      case PARAMETER_SWING:
        if (pattern_generator.swing()) pattern |= LED_ALL;
        break;
      case PARAMETER_OUTPUT_MODE:
        if (pattern_generator.output_mode() == OUTPUT_MODE_DRUMS) pattern |= LED_ALL;
        break;
      case PARAMETER_TAP_TEMPO:
        if (pattern_generator.tap_tempo()) pattern |= LED_ALL;
        break;
      case PARAMETER_GATE_MODE:
        if (pattern_generator.gate_mode()) pattern |= LED_ALL;
        break;
      default:
        break;
    }
  }
  // LEDs live on PD4..PD7.
  PORTD = (PORTD & 0x0F) | (uint8_t)(pattern << 4);
}

static inline void UpdateShiftRegister() {
  static uint8_t previous_state = 0;
  uint8_t state = pattern_generator.state();
  if (state != previous_state) {
    previous_state = state;
    PORTB &= ~_BV(2);  // latch low
    SPDR = state;
    while (!(SPSR & _BV(SPIF))) { }
    PORTB |= _BV(2);   // latch high: outputs update
    if (!state) {
      led_off_timer = 200;  // switch LEDs off, but not right now
    } else {
      led_pattern = pattern_generator.led_pattern();
      led_off_timer = 0;
    }
  }
}

static const uint8_t ticks_granularity[] = { 6, 3, 1 };

static inline void HandleClockResetInputs() {
  static uint8_t previous_inputs = 0;

  uint8_t inputs_value = ~PIND & 0x0F;  // jacks are inverted: bit set = pulse high
  uint8_t num_ticks = 0;
  uint8_t increment = ticks_granularity[pattern_generator.clock_resolution()];
  bool internal = !(internal_clock.bpm() < 40 && !internal_clock.locked());

  // CLOCK
  if (!internal) {
    if ((inputs_value & kInputClock) && !(previous_inputs & kInputClock)) {
      num_ticks = increment;
    }
    if (!(inputs_value & kInputClock) && (previous_inputs & kInputClock)) {
      pattern_generator.ClockFallingEdge();
    }
  } else {
    internal_clock.Tick();
    if (internal_clock.raising_edge()) {
      num_ticks = increment;
    }
    if (internal_clock.past_falling_edge()) {
      pattern_generator.ClockFallingEdge();
    }
  }

  // RESET
  if ((inputs_value & kInputReset) && !(previous_inputs & kInputReset)) {
    pattern_generator.Reset();
    // Same behaviour as the original firmware (see grids.cc): retrigger only
    // during the first 5 "factory testing" power cycles or on internal clock.
    if (pattern_generator.factory_testing() || internal) {
      pattern_generator.Retrigger();
      internal_clock.Reset();
    }
  }
  previous_inputs = inputs_value;

  if (num_ticks) {
    swing_amount = pattern_generator.swing_amount();
    pattern_generator.TickClock(num_ticks);
    if (internal) {
      internal_clock.Shift(swing_amount);
    }
  }
}

enum SwitchState {
  SWITCH_STATE_JUST_PRESSED = 0xfe,
  SWITCH_STATE_PRESSED = 0x00,
  SWITCH_STATE_JUST_RELEASED = 0x01,
  SWITCH_STATE_RELEASED = 0xff
};

static inline void HandleTapButton() {
  static uint8_t switch_state = 0xff;
  static uint16_t switch_hold_time = 0;

  switch_state = switch_state << 1;
  if (PIND & kInputButton) {
    switch_state |= 1;
  }

  if (switch_state == SWITCH_STATE_JUST_PRESSED) {
    if (parameter == PARAMETER_NONE) {
      bool internal = !(internal_clock.bpm() < 40 && !internal_clock.locked());
      if (!pattern_generator.tap_tempo()) {
        pattern_generator.Reset();
        if (pattern_generator.factory_testing() || internal) {
          internal_clock.Reset();
        }
      } else {
        uint32_t new_bpm = (F_CPU * 60L) / (32L * kUpdatePeriod * tap_duration);
        if (new_bpm >= 30 && new_bpm <= 480) {
          internal_clock.Update(new_bpm, pattern_generator.clock_resolution());
          internal_clock.Reset();
          internal_clock.Lock();
        } else {
          internal_clock.Unlock();
        }
        tap_duration = 0;
      }
    }
    switch_hold_time = 0;
  } else if (switch_state == SWITCH_STATE_PRESSED) {
    ++switch_hold_time;
    if (switch_hold_time == 500) {
      long_press_detected = true;
    }
  }
}

ISR(TIMER2_COMPA_vect) {
  static uint8_t switch_debounce_prescaler = 0;

  ++tap_duration;
  ++switch_debounce_prescaler;
  if (switch_debounce_prescaler >= 10) {
    HandleTapButton();
    switch_debounce_prescaler = 0;
  }

  HandleClockResetInputs();
  pattern_generator.IncrementPulseCounter();
  UpdateShiftRegister();
  UpdateLeds();
}

// ----------------------------------------------------------------------------
// MAIN-LOOP SIDE: pot scanning and settings menu
// ----------------------------------------------------------------------------

static int16_t pot_values[ADC_CHANNEL_LAST];

static void ScanPots() {
  if (long_press_detected) {
    if (parameter == PARAMETER_NONE) {
      for (uint8_t i = 0; i < ADC_CHANNEL_LAST; ++i) {
        pot_values[i] = ReadAdc8(i);  // freeze pot values
      }
      parameter = PARAMETER_WAITING;
    } else {
      parameter = PARAMETER_NONE;
      pattern_generator.SaveSettings();
    }
    long_press_detected = false;
  }

  if (parameter == PARAMETER_NONE) {
    uint8_t bpm = ReadAdc8(ADC_CHANNEL_TEMPO);
    bpm = U8U8MulShift8(bpm, 220) + 20;
    if (bpm != internal_clock.bpm() && !internal_clock.locked()) {
      internal_clock.Update(bpm, pattern_generator.clock_resolution());
    }
    PatternGeneratorSettings* settings = pattern_generator.mutable_settings();
    // The pots are wired inverted, as in the original (~Read8).
    settings->options.drums.x = ~ReadAdc8(ADC_CHANNEL_X_CV);
    settings->options.drums.y = ~ReadAdc8(ADC_CHANNEL_Y_CV);
    settings->options.drums.randomness = ~ReadAdc8(ADC_CHANNEL_RANDOMNESS_CV);
    settings->density[0] = ~ReadAdc8(ADC_CHANNEL_BD_DENSITY_CV);
    settings->density[1] = ~ReadAdc8(ADC_CHANNEL_SD_DENSITY_CV);
    settings->density[2] = ~ReadAdc8(ADC_CHANNEL_HH_DENSITY_CV);
  } else {
    for (uint8_t i = 0; i < ADC_CHANNEL_LAST; ++i) {
      int16_t value = ReadAdc8(i);
      int16_t delta = value - pot_values[i];
      if (delta < 0) {
        delta = -delta;
      }
      if (delta > 32) {
        pot_values[i] = value;
        switch (i) {
          case ADC_CHANNEL_BD_DENSITY_CV:
            parameter = PARAMETER_CLOCK_RESOLUTION;
            pattern_generator.set_clock_resolution((255 - value) >> 6);
            internal_clock.Update(internal_clock.bpm(), pattern_generator.clock_resolution());
            pattern_generator.Reset();
            break;
          case ADC_CHANNEL_SD_DENSITY_CV:
            parameter = PARAMETER_TAP_TEMPO;
            pattern_generator.set_tap_tempo(!(value & 0x80));
            if (!pattern_generator.tap_tempo()) {
              internal_clock.Unlock();
            }
            break;
          case ADC_CHANNEL_HH_DENSITY_CV:
            parameter = PARAMETER_SWING;
            pattern_generator.set_swing(!(value & 0x80));
            break;
          case ADC_CHANNEL_X_CV:
            parameter = PARAMETER_OUTPUT_MODE;
            pattern_generator.set_output_mode(!(value & 0x80) ? 1 : 0);
            break;
          case ADC_CHANNEL_Y_CV:
            parameter = PARAMETER_GATE_MODE;
            pattern_generator.set_gate_mode(!(value & 0x80));
            break;
          case ADC_CHANNEL_RANDOMNESS_CV:
            parameter = PARAMETER_CLOCK_OUTPUT;
            pattern_generator.set_output_clock(!(value & 0x80));
            break;
        }
      }
    }
  }
}

// ----------------------------------------------------------------------------

void setup() {
  UCSR0B = 0;      // UART off: D0/D1 are plain inputs (clock lives on D1)
  DDRD = 0xF0;     // PD4..PD7 LEDs out, PD0..PD3 inputs
  PORTD = 0x0F;    // pull-ups on inputs, LEDs off

  pinMode(kLatchPin, OUTPUT);
  digitalWrite(kLatchPin, HIGH);
  SPI.begin();
  SPI.setBitOrder(MSBFIRST);
  SPI.setDataMode(SPI_MODE0);
  SPI.setClockDivider(SPI_CLOCK_DIV2);

  avrlib::Random::Seed(analogRead(A0) ^ (analogRead(A1) << 5) ^ (uint16_t)micros());

  // Fresh Nano (blank EEPROM): start with 4 PPQN, no tap tempo, no swing,
  // drums mode, accents on the accent outputs, trigger (not gate) mode.
  if (eeprom_read_byte((const uint8_t*)0) == 0xFF) {
    eeprom_write_byte((uint8_t*)0, 0xC8);
  }

  internal_clock.Init();
  pattern_generator.Init();
  internal_clock.Update(120, pattern_generator.clock_resolution());

  cli();
  TCCR2A = _BV(WGM21);               // CTC
  TCCR2B = _BV(CS21) | _BV(CS20);    // clk/32
  OCR2A = kUpdatePeriod - 1;
  TCNT2 = 0;
  TIMSK2 = _BV(OCIE2A);
  sei();
}

void loop() {
  ScanPots();
}
