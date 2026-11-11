#ifndef __CROP_TYPE_H__
#define __CROP_TYPE_H__

#include <cstdint>

enum class CropType : uint8_t {
    STRAWBERRY = 0x00,
    GREEN_ONION = 0x01,
    POTATOE = 0x02,
    PUMPKIN = 0x03
};

#endif  // __CROP_TYPE_H__
