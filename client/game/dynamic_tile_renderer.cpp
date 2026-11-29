#include "game/dynamic_tile_renderer.h"

#include <algorithm>

#include "game/tile_status.h"
#include "game/zone_renderer.h"

static constexpr const char* CROPS_SHEET_PATH = ASSETS_DIR "/items/crops.png";
static constexpr const char* ORES_SHEET_PATH = ASSETS_DIR "/tiles/Ores.png";

static constexpr int CROP_CELL = 16;
static constexpr int CROP_BLOCK_HEIGHT = 32;
static constexpr int CROP_TYPES = 4;
static constexpr int CROP_STAGES = 6;

static constexpr int ORE_CELL = 32;
static constexpr int ORE_TYPES = 4;
static constexpr int ORE_ROWS[ORE_TYPES] = {1, 2, 0, 3};

DynamicTileRenderer::DynamicTileRenderer(SDL2pp::Renderer& renderer):
        crops(renderer, CROPS_SHEET_PATH), ores(renderer, ORES_SHEET_PATH) {}

void DynamicTileRenderer::fill(SDL2pp::Renderer& renderer, SDL_Color color,
                               const SDL2pp::Rect& area) {
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(area);
}

int DynamicTileRenderer::ore_row_of(uint8_t sub_type) { return ORE_ROWS[sub_type]; }

int DynamicTileRenderer::crop_column_of(const TileRuntimeInfo& tile) {
    if (TileStatus(tile.flags).ready_to_harvest()) {
        return CROP_STAGES - 1;
    }
    const int phase = std::min<int>(std::max<int>(tile.grow_state, 1), CROP_STAGES);
    return phase - 1;
}

bool DynamicTileRenderer::is_visible(const SDL2pp::Rect& cell, const Camera& camera) {
    return cell.x + cell.w > 0 && cell.y + cell.h > 0 && cell.x < camera.view_width() &&
           cell.y < camera.view_height();
}

void DynamicTileRenderer::draw_soil(SDL2pp::Renderer& renderer, const TileRuntimeInfo& tile,
                                    const SDL2pp::Rect& cell) {
    const TileStatus status(tile.flags);
    if (!status.tilled()) {
        return;
    }
    fill(renderer, status.watered() ? WET_SOIL : DRY_SOIL, cell);
}

void DynamicTileRenderer::draw_plant(SDL2pp::Renderer& renderer, const TileRuntimeInfo& tile,
                                     const SDL2pp::Rect& cell) {
    if (tile.sub_type >= CROP_TYPES) {
        return;
    }
    const SDL2pp::Rect source(crop_column_of(tile) * CROP_CELL,
                              tile.sub_type * CROP_BLOCK_HEIGHT + CROP_CELL, CROP_CELL, CROP_CELL);
    renderer.Copy(crops, source, cell);

    if (TileStatus(tile.flags).needs_water()) {
        fill(renderer, THIRSTY_MARK, SDL2pp::Rect(cell.x + 2, cell.y + 2, 6, 6));
    }
}

void DynamicTileRenderer::draw_ore(SDL2pp::Renderer& renderer, const TileRuntimeInfo& tile,
                                   const SDL2pp::Rect& cell) {
    if (tile.sub_type >= ORE_TYPES) {
        return;
    }
    const SDL2pp::Rect source(0, ore_row_of(tile.sub_type) * ORE_CELL, ORE_CELL, ORE_CELL);
    renderer.Copy(ores, source, cell);
}

void DynamicTileRenderer::draw_content(SDL2pp::Renderer& renderer, const TileRuntimeInfo& tile,
                                       const SDL2pp::Rect& cell) {
    switch (tile.type) {
        case ContentType::PLANT:
            draw_plant(renderer, tile, cell);
            break;
        case ContentType::ORE:
            draw_ore(renderer, tile, cell);
            break;
        case ContentType::DECORATION:
            fill(renderer, DECORATION, cell);
            break;
        default:
            break;
    }
}

void DynamicTileRenderer::draw(
        SDL2pp::Renderer& renderer,
        const std::map<std::pair<uint16_t, uint16_t>, TileRuntimeInfo>& tiles,
        const Camera& camera) {
    const int size = ZoneRenderer::TILE_SIZE;
    for (const auto& entry: tiles) {
        const TileRuntimeInfo& tile = entry.second;
        const SDL2pp::Rect cell(tile.x_tile_position * size - camera.x(),
                                tile.y_tile_position * size - camera.y(), size, size);
        if (!is_visible(cell, camera)) {
            continue;
        }
        draw_soil(renderer, tile, cell);
        draw_content(renderer, tile, cell);
    }
}
