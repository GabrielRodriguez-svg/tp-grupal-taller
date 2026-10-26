#include "layer.h"

#include <algorithm>

#include "layer_type.h"
#include "tile_type.h"

Layer::Layer(const LayerType& type, std::vector<Tile>&& tiles):
        type(type), tiles(std::move(tiles)) {}

uint32_t Layer::get_size() const { return tiles.size(); }

LayerType Layer::get_type() const { return type; }

bool Layer::has_tile(const TileType& tile_type) const {
    return std::any_of(tiles.begin(), tiles.end(),
                       [tile_type](const auto& tile) { return tile.get_type() == tile_type; });
}

const Tile& Layer::get_tile(const int idx) const { return tiles[idx]; }
