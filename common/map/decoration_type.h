#ifndef __DECORATION_TYPES_H__
#define __DECORATION_TYPES_H__

#include <cstdint>

enum class DecorationType : uint8_t {
    CHAIR = 0x01,
    SMALL_TABLE = 0x02,
    TABLE = 0x03,
    ARMCHAIR = 0x04,
    LIBRARY = 0x05,
    DRESSER = 0x06,
    POT = 0x07,  // maceta de plantas
    LAMP = 0x08,
    SMALL_RUG = 0x09,
    LARGE_RUG = 0x0A,
    FIRE_PLACE = 0x0B,
    PIANO = 0x0C,
    TV = 0x0D,
    PICTURE_LEDGE = 0x0E
};

#endif  // __DECORATION_TIPES_H__
