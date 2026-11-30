#ifndef __ORE_H__
#define __ORE_H__

#include <memory>

#include "common/protocol/inventory/ore_type.h"
#include "server/game/inventory/item/item.h"

class Ore: public Item {
private:
    ItemType item_type = ItemType::ORE;
    OreType type;

public:
    explicit Ore(const OreType& type): type(type) {}


    OreType get_ore_type() const;

    ItemType get_type() const override;

    ItemInfo get_info() const override;

    Quality get_quality() const override;

    ActionResultGame use(Context& context) override;

    std::unique_ptr<Item> clone() const override;
};


#endif  // __ORE_H__
