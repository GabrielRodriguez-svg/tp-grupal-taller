#ifndef __DROP_H__
#define __DROP_H__

#include <cstdint>

#include "common/protocol/inventory/item_type.h"

struct Drop {
    ItemType type;
    uint8_t subtype;
    uint16_t amount;
};

#endif  // __DROP_H__
