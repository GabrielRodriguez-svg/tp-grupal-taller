#ifndef __TILE_H__
#define __TILE_H__

#include "../../../common/map/tile_type.h"

#include "property.h"
#include "tile_properties.h"

class Tile {
private:
    TileType type;

public:
    explicit Tile(const TileType type);

    TileType get_type() const;

    ~Tile() = default;
};

#endif  // __TILE_H__
