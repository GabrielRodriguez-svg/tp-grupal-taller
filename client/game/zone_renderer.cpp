#include "game/zone_renderer.h"

#include <algorithm>
#include <stdexcept>

#include "game/tile_colors.h"

ZoneRenderer::ZoneRenderer(const ZoneInfoDTO& zone):
        width(zone.width), height(zone.height), layers(zone.layers) {
    const size_t expected = static_cast<size_t>(width) * height;
    for (const LayerInfo& layer: layers) {
        if (layer.tiles.size() != expected) {
            throw std::invalid_argument("Una capa de la zona no coincide con su tamaño");
        }
    }
    house_areas = HouseFinder::find(layers, width, height);
}

int ZoneRenderer::pixel_width() const { return width * TILE_SIZE; }

int ZoneRenderer::pixel_height() const { return height * TILE_SIZE; }

void ZoneRenderer::draw(SDL2pp::Renderer& renderer, TileLoader& loader,
                        const Camera& camera) const {
    const TileRange range = visible_range(camera);

    for (const LayerInfo& layer: layers) {
        for (int row = range.first_row; row <= range.last_row; ++row) {
            for (int col = range.first_col; col <= range.last_col; ++col) {
                const TileType type = layer.tiles[static_cast<size_t>(row) * width + col].type;
                if (TileColors::is_painted(type) && !is_tall(type) &&
                    !is_part_of_house(type, col, row)) {
                    draw_tile(renderer, loader, camera, layer, type, row, col);
                }
            }
        }
    }
}

// private methods

void ZoneRenderer::draw_tile(SDL2pp::Renderer& renderer, TileLoader& loader, const Camera& camera,
                             const LayerInfo& layer, TileType type, int row, int col) const {
    const int x = col * TILE_SIZE - camera.x();
    const int y = row * TILE_SIZE - camera.y();

    if (loader.draw(renderer, type, col, row, edges_of(layer, type, col, row), x, y, TILE_SIZE)) {
        return;
    }

    const SDL_Color color = TileColors::of(type);
    renderer.SetDrawColor(color.r, color.g, color.b, 255);
    renderer.FillRect(SDL2pp::Rect(x, y, TILE_SIZE, TILE_SIZE));
}

bool ZoneRenderer::is_tall(TileType type) { return type == TileType::TREE; }

bool ZoneRenderer::same_type_at(const LayerInfo& layer, TileType type, int col, int row) const {
    if (col < 0 || row < 0 || col >= width || row >= height) {
        return true;
    }
    return layer.tiles[static_cast<size_t>(row) * width + col].type == type;
}

unsigned ZoneRenderer::edges_of(const LayerInfo& layer, TileType type, int col, int row) const {
    unsigned edges = TileLoader::EDGE_NONE;
    if (!same_type_at(layer, type, col, row - 1)) {
        edges |= TileLoader::EDGE_TOP;
    }
    if (!same_type_at(layer, type, col, row + 1)) {
        edges |= TileLoader::EDGE_BOTTOM;
    }
    if (!same_type_at(layer, type, col - 1, row)) {
        edges |= TileLoader::EDGE_LEFT;
    }
    if (!same_type_at(layer, type, col + 1, row)) {
        edges |= TileLoader::EDGE_RIGHT;
    }
    return edges;
}

const std::vector<HouseArea>& ZoneRenderer::houses() const { return house_areas; }

bool ZoneRenderer::is_part_of_house(TileType type, int col, int row) const {
    if (!HouseFinder::is_house_part(type)) {
        return false;
    }
    return std::any_of(house_areas.begin(), house_areas.end(), [col, row](const HouseArea& house) {
        return col >= house.col && col < house.col + house.cols && row >= house.row &&
               row < house.row + house.rows;
    });
}

void ZoneRenderer::enqueue_tall_tiles(SDL2pp::Renderer& renderer, TileLoader& loader,
                                      const Camera& camera, DrawQueue& queue) const {
    const TileRange range = visible_range(camera);
    const int first_col = std::max(0, range.first_col - 1);
    const int last_col = std::min(width - 1, range.last_col + 1);
    const int last_row = std::min(height - 1, range.last_row + 1);

    for (const LayerInfo& layer: layers) {
        for (int row = range.first_row; row <= last_row; ++row) {
            for (int col = first_col; col <= last_col; ++col) {
                const TileType type = layer.tiles[static_cast<size_t>(row) * width + col].type;
                if (!is_tall(type)) {
                    continue;
                }
                const int base_y = (row + 1) * TILE_SIZE - camera.y();
                queue.add(base_y, [this, &renderer, &loader, &camera, &layer, type, row, col]() {
                    draw_tile(renderer, loader, camera, layer, type, row, col);
                });
            }
        }
    }
}

ZoneRenderer::TileRange ZoneRenderer::visible_range(const Camera& camera) const {
    return TileRange{std::max(0, camera.x() / TILE_SIZE), std::max(0, camera.y() / TILE_SIZE),
                     std::min(width - 1, (camera.x() + camera.view_width() - 1) / TILE_SIZE),
                     std::min(height - 1, (camera.y() + camera.view_height() - 1) / TILE_SIZE)};
}
