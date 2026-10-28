#include "tile_properties.h"

#include "property.h"
#include "tile_type.h"

TileProperties::TileProperties() {
    properties.insert({TileType::EMPTY,
                       Property{.is_solid = false, .is_trigger = false, .is_tillable = false}});

    // GROUND
    properties.insert({TileType::GRASS,
                       Property{.is_solid = false, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::WATER,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::SOIL,
                       Property{.is_solid = false, .is_trigger = false, .is_tillable = true}});
    properties.insert({TileType::VPATH,
                       Property{.is_solid = false, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::HPATH,
                       Property{.is_solid = false, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::LPATH,
                       Property{.is_solid = false, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::RPATH,
                       Property{.is_solid = false, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::COBBLE,
                       Property{.is_solid = false, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::FLOOR,
                       Property{.is_solid = false, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::WOOD_FLOOR,
                       Property{.is_solid = false, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::RUG,
                       Property{.is_solid = false, .is_trigger = false, .is_tillable = false}});

    // Structures
    properties.insert({TileType::TREE,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::FENCE,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::BRIDGE,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::HOUSE_ROOF,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::HOUSE_WALL,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::HOUSE_DOOR,
                       Property{.is_solid = true, .is_trigger = true, .is_tillable = false}});
    properties.insert({TileType::WALL,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::INDOOR_WALL,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::STAIRS_UP,
                       Property{.is_solid = true, .is_trigger = true, .is_tillable = false}});
    properties.insert({TileType::STAIRS_DOWN,
                       Property{.is_solid = true, .is_trigger = true, .is_tillable = false}});
    properties.insert({TileType::STALL,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::FOUNTAIN,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::CAVE_ENTRANCE,
                       Property{.is_solid = true, .is_trigger = true, .is_tillable = false}});
    properties.insert({TileType::BUNDLE_TABLE,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::BUNDLE_TABLE,
                       Property{.is_solid = true, .is_trigger = false, .is_tillable = false}});
    properties.insert({TileType::EXIT_TRIGGER,
                       Property{.is_solid = false, .is_trigger = true, .is_tillable = false}});

    // objects
}
