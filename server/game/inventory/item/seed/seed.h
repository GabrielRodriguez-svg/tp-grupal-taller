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
    Quality quality = Quality::Base;
    uint8_t water_per_day;
    uint8_t days_to_harvest;

public:
    explicit Seed(SeedType seed_type, uint8_t water_per_day, uint8_t days_to_harvest);

    SeedType get_seed_type() const;

    ItemType get_type() const override;

    ItemInfo get_info() const override;

    Quality get_quality() const override;
};

#endif  // __SEED_H__
