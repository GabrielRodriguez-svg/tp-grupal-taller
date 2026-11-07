#ifndef __ITEM_INFO_H__
#define __ITEM_INFO_H__

#include <cstdint>

#include "item_type.h"

struct ItemInfo {
    uint8_t item_type;  // si es tool, seed, etc
    uint8_t subtype;    // para un tool si es sword, pickaxe, etc
};

struct ItemInfoWithAmount {
    ItemInfo info;
    uint8_t amount;
};


#endif  // __ITEM_INFO_H__
