#ifndef __RUNTIME_TILE_H__
#define __RUNTIME_TILE_H__

#include <variant>

#include "../../placed_decoration.h"
#include "../../plant/plant.h"
#include "common/protocol/inventory/ore_type.h"
#include "server/game/inventory/chest.h"

struct RuntimeTile {
    bool tilled = false;
    uint8_t ore_mining_progress = 0;
    std::variant<std::monostate, Plant, PlacedDecoration, OreType, Chest> content;
};

#endif  // __RUNTIME_TILE_H__
