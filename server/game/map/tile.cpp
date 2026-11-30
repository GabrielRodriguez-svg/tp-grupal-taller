#include "tile.h"

#include "common/map/tile_type.h"

Tile::Tile(const TileType type): type(type) {}

TileType Tile::get_type() const { return type; }
