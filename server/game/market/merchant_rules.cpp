#include "merchant_rules.h"

bool merchant_buys(NpcType merchant, const CatalogEntry& entry) {
    switch (merchant) {
        case NpcType::PIERRE:
            return entry.type == ItemType::CROP || entry.type == ItemType::ANIMAL_PRODUCT;
        case NpcType::CLINT:
            return entry.type == ItemType::ORE;
        case NpcType::MARNIE:
            return false;
        case NpcType::ROBIN:
            return false;
    }
    return false;
}

bool merchant_sells(NpcType merchant, const CatalogEntry& entry) {
    switch (merchant) {
        case NpcType::PIERRE:
            return entry.type == ItemType::SEED;
        case NpcType::ROBIN:
            return entry.type == ItemType::DECORATION || entry.type == ItemType::CHEST;
        case NpcType::CLINT:
        case NpcType::MARNIE:
            return false;
    }
    return false;
}
