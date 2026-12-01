#include "game/zone_renderer.h"

#include <algorithm>
#include <stdexcept>

ZoneRenderer::ZoneRenderer(const ZoneInfoDTO& zone):
        width(zone.width), height(zone.height), layers(zone.layers) {
    const size_t expected = static_cast<size_t>(width) * height;
    for (const LayerInfo& layer: layers) {
        if (layer.tiles.size() != expected) {
            throw std::invalid_argument("Una capa de la zona no coincide con su tamaño");
        }
    }
}

int ZoneRenderer::pixel_width() const { return width * TILE_SIZE; }

int ZoneRenderer::pixel_height() const { return height * TILE_SIZE; }

void ZoneRenderer::draw(SDL2pp::Renderer& renderer, const TilesetCatalog& catalog,
                        const Camera& camera) const {
    const TileRange range = visible_range(camera);

    for (const LayerInfo& layer: layers) {
        if (!is_ground(layer.layer_type)) {
            continue;
        }
        for (int row = range.first_row; row <= range.last_row; ++row) {
            for (int col = range.first_col; col <= range.last_col; ++col) {
                draw_tile(renderer, catalog, camera, id_at(layer, col, row), col, row);
            }
        }
    }
}

void ZoneRenderer::enqueue_structures(SDL2pp::Renderer& renderer, const TilesetCatalog& catalog,
                                      const Camera& camera, DrawQueue& queue) const {
    const TileRange range = visible_range(camera);

    for (const LayerInfo& layer: layers) {
        if (is_ground(layer.layer_type)) {
            continue;
        }
        for (int row = range.first_row; row <= range.last_row; ++row) {
            for (int col = range.first_col; col <= range.last_col; ++col) {
                const uint32_t id = id_at(layer, col, row);
                if (id == 0) {
                    continue;  // celda vacía: no hace falta ordenar nada
                }
                const int base_y = (row + 1) * TILE_SIZE - camera.y();
                queue.add(base_y, [this, &renderer, &catalog, &camera, id, col, row]() {
                    draw_tile(renderer, catalog, camera, id, col, row);
                });
            }
        }
    }
}

// private methods

bool ZoneRenderer::is_ground(LayerType type) {
    return type == LayerType::LAND || type == LayerType::DECORATION_LAND;
}

uint32_t ZoneRenderer::id_at(const LayerInfo& layer, int col, int row) const {
    return layer.tiles[static_cast<size_t>(row) * width + col].id;
}

void ZoneRenderer::draw_tile(SDL2pp::Renderer& renderer, const TilesetCatalog& catalog,
                             const Camera& camera, uint32_t id, int col, int row) const {
    const SDL2pp::Rect dest(col * TILE_SIZE - camera.x(), row * TILE_SIZE - camera.y(), TILE_SIZE,
                            TILE_SIZE);
    catalog.draw(renderer, id, dest);
}

ZoneRenderer::TileRange ZoneRenderer::visible_range(const Camera& camera) const {
    return TileRange{std::max(0, camera.x() / TILE_SIZE), std::max(0, camera.y() / TILE_SIZE),
                     std::min(width - 1, (camera.x() + camera.view_width() - 1) / TILE_SIZE),
                     std::min(height - 1, (camera.y() + camera.view_height() - 1) / TILE_SIZE)};
}
