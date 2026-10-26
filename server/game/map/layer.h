#ifndef __LAYER_H__
#define __LAYER_H__

#include <utility>
#include <vector>

#include "layer_type.h"
#include "tile.h"
#include "tile_type.h"

class Layer {
private:
    LayerType type;
    std::vector<Tile> tiles;

public:
    Layer(const LayerType& type, std::vector<Tile>&& tiles);

    uint32_t get_size() const;

    LayerType get_type() const;

    bool has_tile(const TileType& tile_type) const;

    const Tile& get_tile(const int idx) const;
};

#endif  // __LAYER_H__
