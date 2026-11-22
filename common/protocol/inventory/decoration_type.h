#ifndef __DECORATION_TYPE_H__
#define __DECORATION_TYPE_H__

#include <cstdint>

enum class ItemDecorationType : uint8_t {
    NONE = 0x00,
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
    PICTURE_LEDGE = 0x0E,

    COUNT  // para validar valores recibidos y recorrer el enum en tests
};

enum class PlacedDecorationType : uint8_t {
    CHAIR = 0x01,
    SMALL_TABLE = 0x02,
    TABLE = 0x03,
    ARMCHAIR = 0x04,
    LIBRARY = 0x05,
    DRESSER = 0x06,
    POT = 0x07,
    LAMP = 0x08,
    SMALL_RUG = 0x09,
    LARGE_RUG = 0x0A,
    FIRE_PLACE = 0x0B,
    PIANO = 0x0C,
    TV = 0x0D,
    PICTURE_LEDGE = 0x0E,

    COUNT
};


#endif  // __DECORATION_TYPE_H__
