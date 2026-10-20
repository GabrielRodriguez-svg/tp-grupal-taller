#include "tile.h"

Tile::Tile(const TileType& type): type(type) {}

TileType Tile::get_type() const { return type; }
