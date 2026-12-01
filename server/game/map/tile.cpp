#include "tile.h"

#include "common/map/tile_type.h"

Tile::Tile(const TileType type): id(static_cast<uint32_t>(type)), type(type), farm_land(false) {}

Tile::Tile(uint32_t id, bool farm_land):
        id(id),
        type(id == 0 ? std::optional(TileType::EMPTY) : std::nullopt),
        farm_land(farm_land) {}

uint32_t Tile::get_id() const { return id; }
std::optional<TileType> Tile::get_type() const { return type; }
bool Tile::is_farm_land() const { return farm_land; }
