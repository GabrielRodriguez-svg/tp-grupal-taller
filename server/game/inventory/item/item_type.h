#ifndef __ITEM_TYPE_H__
#define __ITEM_TYPE_H__

#include <cstdint>

enum class ItemType : uint8_t {
    NONE = 0x00,
    TOOL = 0x01,
    CROP = 0x02,
    SEED = 0x03,
    ORE = 0x04,
    ANIMAL_PRODUCT = 0x05,  // milk & egg
    CHEST = 0x06,
    DECORATION = 0x07
};

#endif  // __ITEM_TYPE_H__
