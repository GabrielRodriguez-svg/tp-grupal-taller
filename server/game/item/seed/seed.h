#ifndef __SEED_H__
#define __SEED_H__

#include <cstdint>

#include "../item.h"
#include "../item_type.h"

#include "seed_type.h"

class Seed: public Item {
private:
    SeedType seed_type;
    ItemType item_type = ItemType::SEED;

public:
    explicit Seed(SeedType seed_type);

    SeedType get_seed_type() const;

    ItemType get_type() const override;

    ItemInfo get_info() const override;
};

#endif  // __SEED_H__
