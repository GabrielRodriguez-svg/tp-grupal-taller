#ifndef __RUNTIME_TILE_H__
#define __RUNTIME_TILE_H__

#include <variant>

#include "../../ore.h"
#include "../../placed_decoration.h"
#include "../../plant/plant.h"

struct RuntimeTile {
    bool tilled = false;
    std::variant<std::monostate, Plant, PlacedDecoration, Ore> content;
};

#endif  // __RUNTIME_TILE_H__
