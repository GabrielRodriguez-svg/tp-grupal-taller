#ifndef __CHEST_ITEM_H__
#define __CHEST_ITEM_H__

#include <memory>

#include "server/game/inventory/item/item.h"

class ChestItem: public Item {
public:
    ItemType get_type() const override;
    ItemInfo get_info() const override;
    Quality get_quality() const override;
    ActionResultGame use(Context& context) override;
    std::unique_ptr<Item> clone() const override;
};

#endif
