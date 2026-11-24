#include "game/zone_renderer.h"

#include <algorithm>
#include <stdexcept>

ZoneRenderer::ZoneRenderer(const ServerOp::ZoneInfoDTO& zone):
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

void ZoneRenderer::draw(SDL2pp::Renderer& renderer, TileLoader& loader,
                        const Camera& camera) const {
    const int first_col = std::max(0, camera.x() / TILE_SIZE);
    const int first_row = std::max(0, camera.y() / TILE_SIZE);
    const int last_col = std::min(width - 1, (camera.x() + camera.view_width() - 1) / TILE_SIZE);
    const int last_row = std::min(height - 1, (camera.y() + camera.view_height() - 1) / TILE_SIZE);

    for (const LayerInfo& layer: layers) {
        for (int row = first_row; row <= last_row; ++row) {
            for (int col = first_col; col <= last_col; ++col) {
                const TileType type = layer.tiles[static_cast<size_t>(row) * width + col].type;
                if (type != TileType::EMPTY && !is_tall(type)) {
                    draw_tile(renderer, loader, camera, layer, type, row, col);
                }
            }
        }

        for (int row = first_row; row <= std::min(height - 1, last_row + 1); ++row) {
            for (int col = std::max(0, first_col - 1); col <= std::min(width - 1, last_col + 1);
                 ++col) {
                const TileType type = layer.tiles[static_cast<size_t>(row) * width + col].type;
                if (is_tall(type)) {
                    draw_tile(renderer, loader, camera, layer, type, row, col);
                }
            }
        }
    }
}

bool ZoneRenderer::is_blocked(int pixel_x, int pixel_y) const {
    if (pixel_x < 0 || pixel_y < 0 || pixel_x >= pixel_width() || pixel_y >= pixel_height()) {
        return true;
    }

    const int col = pixel_x / TILE_SIZE;
    const int row = pixel_y / TILE_SIZE;

    bool solid = false;
    bool water = false;
    bool bridge = false;
    for (const LayerInfo& layer: layers) {
        const TileType type = layer.tiles[static_cast<size_t>(row) * width + col].type;
        if (type == TileType::WATER) {
            water = true;
        } else if (type == TileType::BRIDGE) {
            bridge = true;
        } else if (is_solid(type)) {
            solid = true;
        }
    }

    return solid || (water && !bridge);
}

// private methods

void ZoneRenderer::draw_tile(SDL2pp::Renderer& renderer, TileLoader& loader, const Camera& camera,
                             const LayerInfo& layer, TileType type, int row, int col) const {
    const int x = col * TILE_SIZE - camera.x();
    const int y = row * TILE_SIZE - camera.y();

    if (loader.draw(renderer, type, col, row, edges_of(layer, type, col, row), x, y, TILE_SIZE)) {
        return;
    }

    const SDL_Color color = color_of(type);
    renderer.SetDrawColor(color.r, color.g, color.b, 255);
    renderer.FillRect(SDL2pp::Rect(x, y, TILE_SIZE, TILE_SIZE));
}

bool ZoneRenderer::is_tall(TileType type) { return type == TileType::TREE; }

bool ZoneRenderer::is_solid(TileType type) {
    switch (type) {
        case TileType::TREE:
        case TileType::FENCE:
        case TileType::HOUSE_ROOF:
        case TileType::HOUSE_WALL:
        case TileType::WALL:
        case TileType::INDOOR_WALL:
        case TileType::STALL:
        case TileType::FOUNTAIN:
        case TileType::BUNDLE_TABLE:
        case TileType::ROCK:
        case TileType::STUMP:
        case TileType::SIGN:
        case TileType::LAMP:
            return true;
        default:
            return false;
    }
}

SDL_Color ZoneRenderer::color_of(TileType type) {
    switch (type) {
        case TileType::GRASS:
            return {96, 160, 72, 255};
        case TileType::WATER:
            return {64, 120, 200, 255};
        case TileType::SOIL:
            return {110, 74, 42, 255};
        case TileType::VPATH:
        case TileType::HPATH:
        case TileType::LPATH:
        case TileType::RPATH:
            return {194, 170, 120, 255};
        case TileType::COBBLE:
            return {140, 140, 140, 255};
        case TileType::FLOOR:
        case TileType::WOOD_FLOOR:
            return {160, 120, 80, 255};
        case TileType::TREE:
            return {34, 100, 40, 255};
        case TileType::FENCE:
            return {130, 90, 50, 255};
        case TileType::HOUSE_ROOF:
            return {170, 60, 50, 255};
        case TileType::HOUSE_WALL:
            return {225, 205, 170, 255};
        case TileType::HOUSE_DOOR:
            return {90, 50, 30, 255};
        case TileType::FLOWERS:
            return {230, 120, 170, 255};
        case TileType::ROCK:
            return {120, 120, 125, 255};
        default:
            return {255, 0, 255, 255};
    }
}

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
