#ifndef GRIDS_BANK_MAPS_H_
#define GRIDS_BANK_MAPS_H_

#include "avrlib_compat.h"

namespace grids {

extern const prog_uint8_t* const jungle_drum_map[5][5] PROGMEM;
extern const prog_uint8_t* const uk_garage_drum_map[5][5] PROGMEM;
extern const prog_uint8_t* const dub_drum_map[5][5] PROGMEM;
extern const prog_uint8_t* const trap_drum_map[5][5] PROGMEM;
extern const prog_uint8_t* const synthwave_drum_map[5][5] PROGMEM;

}  // namespace grids

#endif  // GRIDS_BANK_MAPS_H_
