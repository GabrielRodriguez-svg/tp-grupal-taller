#include "properties.h"

#include "common/map/decoration_type.h"
#include "common/map/tile_type.h"

#include "property.h"

void Properties::load_tile_properties() {
    tile_properties.insert({TileType::EMPTY, TileProperty{.is_solid = false,
                                                          .is_trigger = false,
                                                          .is_tillable = false,
                                                          .is_placeable = false}});

    // GROUND
    tile_properties.insert({TileType::GRASS, TileProperty{.is_solid = false,
                                                          .is_trigger = false,
                                                          .is_tillable = false,
                                                          .is_placeable = true}});
    tile_properties.insert({TileType::WATER, TileProperty{.is_solid = true,
                                                          .is_trigger = false,
                                                          .is_tillable = false,
                                                          .is_placeable = false}});
    tile_properties.insert({TileType::SOIL, TileProperty{.is_solid = false,
                                                         .is_trigger = false,
                                                         .is_tillable = true,
                                                         .is_placeable = false}});
    tile_properties.insert({TileType::VPATH, TileProperty{.is_solid = false,
                                                          .is_trigger = false,
                                                          .is_tillable = false,
                                                          .is_placeable = false}});
    tile_properties.insert({TileType::HPATH, TileProperty{.is_solid = false,
                                                          .is_trigger = false,
                                                          .is_tillable = false,
                                                          .is_placeable = false}});
    tile_properties.insert({TileType::LPATH, TileProperty{.is_solid = false,
                                                          .is_trigger = false,
                                                          .is_tillable = false,
                                                          .is_placeable = false}});
    tile_properties.insert({TileType::RPATH, TileProperty{.is_solid = false,
                                                          .is_trigger = false,
                                                          .is_tillable = false,
                                                          .is_placeable = false}});
    tile_properties.insert({TileType::COBBLE, TileProperty{.is_solid = false,
                                                           .is_trigger = false,
                                                           .is_tillable = false,
                                                           .is_placeable = false}});
    tile_properties.insert({TileType::FLOOR, TileProperty{.is_solid = false,
                                                          .is_trigger = false,
                                                          .is_tillable = false,
                                                          .is_placeable = true}});
    tile_properties.insert({TileType::WOOD_FLOOR, TileProperty{.is_solid = false,
                                                               .is_trigger = false,
                                                               .is_tillable = false,
                                                               .is_placeable = true}});
    tile_properties.insert({TileType::RUG, TileProperty{.is_solid = false,
                                                        .is_trigger = false,
                                                        .is_tillable = false,
                                                        .is_placeable = true}});

    // Structures
    tile_properties.insert({TileType::TREE, TileProperty{.is_solid = true,
                                                         .is_trigger = false,
                                                         .is_tillable = false,
                                                         .is_placeable = false}});
    tile_properties.insert({TileType::FENCE, TileProperty{.is_solid = true,
                                                          .is_trigger = false,
                                                          .is_tillable = false,
                                                          .is_placeable = false}});
    tile_properties.insert({TileType::BRIDGE, TileProperty{.is_solid = true,
                                                           .is_trigger = false,
                                                           .is_tillable = false,
                                                           .is_placeable = false}});
    tile_properties.insert({TileType::HOUSE_ROOF, TileProperty{.is_solid = true,
                                                               .is_trigger = false,
                                                               .is_tillable = false,
                                                               .is_placeable = false}});
    tile_properties.insert({TileType::HOUSE_WALL, TileProperty{.is_solid = true,
                                                               .is_trigger = false,
                                                               .is_tillable = false,
                                                               .is_placeable = false}});
    tile_properties.insert({TileType::HOUSE_DOOR, TileProperty{.is_solid = true,
                                                               .is_trigger = true,
                                                               .is_tillable = false,
                                                               .is_placeable = false}});
    tile_properties.insert({TileType::WALL, TileProperty{.is_solid = true,
                                                         .is_trigger = false,
                                                         .is_tillable = false,
                                                         .is_placeable = false}});
    tile_properties.insert({TileType::INDOOR_WALL, TileProperty{.is_solid = true,
                                                                .is_trigger = false,
                                                                .is_tillable = false,
                                                                .is_placeable = false}});
    tile_properties.insert({TileType::STAIRS_UP, TileProperty{.is_solid = false,
                                                              .is_trigger = true,
                                                              .is_tillable = false,
                                                              .is_placeable = false}});
    tile_properties.insert({TileType::STAIRS_DOWN, TileProperty{.is_solid = true,
                                                                .is_trigger = true,
                                                                .is_tillable = false,
                                                                .is_placeable = false}});
    tile_properties.insert({TileType::STALL, TileProperty{.is_solid = true,
                                                          .is_trigger = false,
                                                          .is_tillable = false,
                                                          .is_placeable = false}});
    tile_properties.insert({TileType::FOUNTAIN, TileProperty{.is_solid = true,
                                                             .is_trigger = false,
                                                             .is_tillable = false,
                                                             .is_placeable = false}});
    tile_properties.insert({TileType::CAVE_ENTRANCE, TileProperty{.is_solid = false,
                                                                  .is_trigger = true,
                                                                  .is_tillable = false,
                                                                  .is_placeable = false}});
    tile_properties.insert({TileType::BUNDLE_TABLE, TileProperty{.is_solid = true,
                                                                 .is_trigger = false,
                                                                 .is_tillable = false,
                                                                 .is_placeable = false}});
    tile_properties.insert({TileType::BUNDLE_TABLE, TileProperty{.is_solid = true,
                                                                 .is_trigger = false,
                                                                 .is_tillable = false,
                                                                 .is_placeable = false}});
    tile_properties.insert({TileType::EXIT_TRIGGER, TileProperty{.is_solid = false,
                                                                 .is_trigger = true,
                                                                 .is_tillable = false,
                                                                 .is_placeable = false}});

    // Objects
    tile_properties.insert({TileType::FLOWERS, TileProperty{.is_solid = false,
                                                            .is_trigger = false,
                                                            .is_tillable = false,
                                                            .is_placeable = false}});
    tile_properties.insert({TileType::ROCK, TileProperty{.is_solid = true,
                                                         .is_trigger = false,
                                                         .is_tillable = false,
                                                         .is_placeable = false}});
    tile_properties.insert({TileType::STUMP, TileProperty{.is_solid = true,
                                                          .is_trigger = false,
                                                          .is_tillable = false,
                                                          .is_placeable = false}});
    tile_properties.insert({TileType::SIGN, TileProperty{.is_solid = true,
                                                         .is_trigger = false,
                                                         .is_tillable = false,
                                                         .is_placeable = false}});
    tile_properties.insert({TileType::LAMP, TileProperty{.is_solid = true,
                                                         .is_trigger = false,
                                                         .is_tillable = false,
                                                         .is_placeable = false}});
    tile_properties.insert({TileType::BED, TileProperty{.is_solid = false,
                                                        .is_trigger = false,
                                                        .is_tillable = false,
                                                        .is_placeable = false}});
}

void Properties::load_decoration_properties() {
    // las dimensiones son en cantidad de tiles
    decoration_properties.insert(
            {DecorationType::CHAIR,
             DecorationProperty{.is_solid = true, .width_dimension = 1, .height_dimension = 1}});
    decoration_properties.insert(
            {DecorationType::SMALL_TABLE,
             DecorationProperty{.is_solid = true, .width_dimension = 1, .height_dimension = 1}});
    decoration_properties.insert(
            {DecorationType::TABLE,
             DecorationProperty{.is_solid = true, .width_dimension = 2, .height_dimension = 1}});
    decoration_properties.insert(
            {DecorationType::ARMCHAIR,
             DecorationProperty{.is_solid = true, .width_dimension = 2, .height_dimension = 1}});
    decoration_properties.insert(
            {DecorationType::LIBRARY,
             DecorationProperty{.is_solid = true, .width_dimension = 2, .height_dimension = 2}});
    decoration_properties.insert(
            {DecorationType::DRESSER,
             DecorationProperty{.is_solid = true, .width_dimension = 2, .height_dimension = 1}});
    decoration_properties.insert(
            {DecorationType::POT,
             DecorationProperty{.is_solid = true, .width_dimension = 1, .height_dimension = 1}});
    decoration_properties.insert(
            {DecorationType::SMALL_RUG,
             DecorationProperty{.is_solid = false, .width_dimension = 2, .height_dimension = 2}});
    decoration_properties.insert(
            {DecorationType::LARGE_RUG,
             DecorationProperty{.is_solid = false, .width_dimension = 4, .height_dimension = 3}});
    decoration_properties.insert(
            {DecorationType::FIRE_PLACE,
             DecorationProperty{.is_solid = true, .width_dimension = 3, .height_dimension = 2}});
    decoration_properties.insert(
            {DecorationType::PIANO,
             DecorationProperty{.is_solid = true, .width_dimension = 2, .height_dimension = 1}});
    decoration_properties.insert(
            {DecorationType::TV,
             DecorationProperty{.is_solid = true, .width_dimension = 2, .height_dimension = 1}});
    decoration_properties.insert(
            {DecorationType::PICTURE_LEDGE,
             DecorationProperty{.is_solid = true, .width_dimension = 1, .height_dimension = 1}});
}

Properties::Properties() {
    load_tile_properties();
    load_decoration_properties();
}

TileProperty Properties::get_tile_property(const TileType& type) const {
    return tile_properties.at(type);
}

DecorationProperty Properties::get_decoration_property(const DecorationType& type) const {
    return decoration_properties.at(type);
}
