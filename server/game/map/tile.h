#ifndef __TILE_H__
#define __TILE_H__

#include "property.h"
#include "tile_properties.h"
#include "tile_type.h"

class Tile {
private:
    TileType type;

public:
    explicit Tile(const TileType type);

    TileType get_type() const;

    ~Tile() = default;
};

#endif  // __TILE_H__
