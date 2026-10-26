#include "tile_properties.h"

#include "tile_type.h"

TileProperties::TileProperties() {
    properties.insert({TileType::GRASS, Property{.is_solid = false, .is_trigger = false}});

    properties.insert({TileType::WATER, Property{.is_solid = true, .is_trigger = false}});

    properties.insert({TileType::EMPTY, Property{.is_solid = false, .is_trigger = false}});
}
