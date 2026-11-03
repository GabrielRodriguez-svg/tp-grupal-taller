#ifndef __LAYER_TYPE_H__
#define __LAYER_TYPE_H__

#include <cstdint>

enum class LayerType : uint8_t { GROUND = 0x00, STRUCTURES = 0x01, OBJECTS = 0x02 };

#endif  // __LAYER_TYPE_H__
