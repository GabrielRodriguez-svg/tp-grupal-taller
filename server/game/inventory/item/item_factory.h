#ifndef __ITEM_FACTORY_H__
#define __ITEM_FACTORY_H__

#include <memory>

#include "common/protocol/inventory/item_info.h"
#include "server/game/inventory/item/item.h"


std::unique_ptr<Item> make_item(const ItemInfo& info);

#endif  // __ITEM_FACTORY_H__
