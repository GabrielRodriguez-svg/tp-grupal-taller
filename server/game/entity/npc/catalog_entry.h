#ifndef __CATALOG_ENTRY_H__
#define __CATALOG_ENTRY_H__

#include <cstdint>

#include "../../../../common/protocol/inventory/item_type.h"

struct CatalogEntry {
    ItemType type;
    uint8_t subtype;
};

#endif  // __CATALOG_ENTRY_H__
