#ifndef __TILE_H__
#define __TILE_H__

#include <cstdint>
#include <optional>

#include "../../../common/map/tile_type.h"

#include "property.h"

class Tile {
private:
    uint32_t id;
    std::optional<TileType> type;
    bool farm_land;

public:
    explicit Tile(const TileType type);
    explicit Tile(uint32_t id, bool farm_land = false);

    uint32_t get_id() const;
    std::optional<TileType> get_type() const;
    bool is_farm_land() const;

    ~Tile() = default;
};

#endif  // __TILE_H__
