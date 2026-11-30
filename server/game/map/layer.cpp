#include "layer.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <utility>
#include <vector>

#include "common/map/layer_type.h"
#include "common/map/tile_info.h"
#include "common/map/tile_type.h"
#include "server/game/map/tile.h"

Layer::Layer(const LayerType& type, std::vector<Tile>&& tiles):
        type(type), tiles(std::move(tiles)) {}

uint32_t Layer::get_size() const { return tiles.size(); }

LayerType Layer::get_type() const { return type; }

bool Layer::has_tile(const TileType& tile_type) const {
    return std::any_of(tiles.begin(), tiles.end(),
                       [tile_type](const auto& tile) { return tile.get_type() == tile_type; });
}

const Tile& Layer::get_tile(uint16_t x, uint16_t y, uint16_t width) const {
    auto idx = y * width + x;
    return tiles[idx];
}

std::vector<TileMapInfo> Layer::get_all_tiles() const {
    std::vector<TileMapInfo> all_tiles{};
    all_tiles.reserve(tiles.size());

    std::transform(tiles.begin(), tiles.end(), std::back_inserter(all_tiles),
                   [](const auto& tile) { return TileMapInfo{.type = tile.get_type()}; });

    return all_tiles;
}
