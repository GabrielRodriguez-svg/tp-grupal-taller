#include "layer.h"

#include <cstdint>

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

std::vector<TileMapInfo> Layer::get_all_tiles(uint16_t width, uint16_t height) const {
    std::vector<TileMapInfo> all_tiles{};

    for (uint16_t j = 0; j < height; j++) {
        for (uint16_t i = 0; i < width; i++) {
            auto& tile_ = get_tile(i, j, width);
            all_tiles.emplace_back(TileMapInfo{
                    .x_tile_position = i,
                    .y_tile_position = j,
                    .tile_type = tile_.get_type(),
            });
        }
    }
    return all_tiles;
}
