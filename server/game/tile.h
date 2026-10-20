#ifndef __TILE_H__
#define __TILE_H__

#include "tile_type.h"

class Tile {
private:
    TileType type;

public:
    explicit Tile(const TileType& type);

    TileType get_type() const;
};

#endif  // __TILE_H__
