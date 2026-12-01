#ifndef __LAYER_TYPE_H__
#define __LAYER_TYPE_H__

#include <cstdint>

enum class LayerType : uint8_t {
    LAND = 0x00,
    DECORATION_LAND = 0x01,
    STRUCTURES = 0x02,
    EXTRA = 0x03
};

#endif  // __LAYER_TYPE_H__
