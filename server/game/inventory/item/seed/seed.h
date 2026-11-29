#ifndef __SEED_H__
#define __SEED_H__

#include <cstdint>
#include <memory>

#include "../../../../../common/protocol/inventory/item_type.h"
#include "../../../../../common/protocol/inventory/seed_type.h"
#include "../item.h"

class Seed: public Item {
private:
    SeedType seed_type;
    ItemType item_type = ItemType::SEED;
    Quality quality = Quality::Base;

public:
    explicit Seed(SeedType seed_type);

    SeedType get_seed_type() const;

    ItemType get_type() const override;

    ItemInfo get_info() const override;

    Quality get_quality() const override;

    ActionResultGame use(Context& context) override;

    std::unique_ptr<Item> clone() const override;
};

#endif  // __SEED_H__
