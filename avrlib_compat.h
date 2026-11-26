#ifndef AVRLIB_COMPAT_H_
#define AVRLIB_COMPAT_H_

#include <Arduino.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h>

// LED bit positions, as in the original grids/hardware_config.h
enum LedBits {
  LED_CLOCK = 1,
  LED_HH = 2,
  LED_SD = 4,
  LED_BD = 8,
  LED_ALL = LED_CLOCK | LED_BD | LED_SD | LED_HH
};

// Legacy AVR PROGMEM typedefs removed in modern avr-libc
typedef char prog_char;
typedef uint8_t prog_uint8_t;
typedef uint16_t prog_uint16_t;
typedef uint32_t prog_uint32_t;

#define DISALLOW_COPY_AND_ASSIGN(TypeName) \
  TypeName(const TypeName&);               \
  void operator=(const TypeName&)

// avrlib/op.h replacements
static inline uint16_t U8U8Mul(uint8_t a, uint8_t b) {
  return (uint16_t)a * b;
}
static inline uint8_t U8U8MulShift8(uint8_t a, uint8_t b) {
  return (uint8_t)(((uint16_t)a * b) >> 8);
}
static inline uint8_t U8Mix(uint8_t a, uint8_t b, uint8_t balance) {
  return (uint8_t)((((uint16_t)a * (255 - balance)) + ((uint16_t)b * balance)) >> 8);
}

// Small, fast, ISR-safe PRNG (16-bit LCG; uses the high byte).
namespace avrlib {
class Random {
 public:
  static inline void Seed(uint16_t seed) { state_ = seed ? seed : 1; }
  static inline void Update() { state_ = state_ * 25173u + 13849u; }
  static inline uint8_t state() { return (uint8_t)(state_ >> 8); }
  static inline uint8_t GetByte() { Update(); return state(); }
 private:
  static uint16_t state_;
};
}  // namespace avrlib

#endif  // AVRLIB_COMPAT_H_
