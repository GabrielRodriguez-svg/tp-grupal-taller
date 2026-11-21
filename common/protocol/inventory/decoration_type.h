#ifndef __DECORATION_TYPE_H__
#define __DECORATION_TYPE_H__

#include <cstdint>

enum class ItemDecorationType : uint8_t {
    NONE = 0x00,
    TABLE = 0x01,

    CARPET = 0x02,  // etc -> completar luego con los distintos tipos de decoraciones que hay
};

enum class PlacedDecorationType : uint8_t {
    TABLE = 0x01,
    CARPET = 0x02,
};


#endif  // __DECORATION_TYPE_H__
