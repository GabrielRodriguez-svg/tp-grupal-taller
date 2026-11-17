#ifndef __LAYER_H__
#define __LAYER_H__

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

#include "../../../common/map/layer_type.h"
#include "../../../common/map/tile_info.h"
#include "../../../common/map/tile_type.h"

#include "tile.h"

class Layer {
private:
    LayerType type;
    std::vector<Tile> tiles;

public:
    Layer(const LayerType& type, std::vector<Tile>&& tiles);

    uint32_t get_size() const;

    LayerType get_type() const;

    bool has_tile(const TileType& tile_type) const;

    const Tile& get_tile(uint16_t x, uint16_t y, uint16_t width) const;

    std::vector<TileMapInfo> get_all_tiles(uint16_t width, uint16_t height) const;
};

#endif  // __LAYER_H__
