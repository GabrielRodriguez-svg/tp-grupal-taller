#include "game/dynamic_tile_renderer.h"

#include <algorithm>

#include "game/decoration_cells.h"
#include "game/farmland_cells.h"
#include "game/ore_cells.h"
#include "game/tile_status.h"
#include "game/zone_renderer.h"

static constexpr const char* CROPS_SHEET_PATH = ASSETS_DIR "/items/crops.png";
static constexpr const char* CHEST_PATH = ASSETS_DIR "/items/chest.png";
static constexpr const char* NEEDS_WATER_PATH = ASSETS_DIR "/tiles/CropNeedsWaterTile.png";
static constexpr int NEEDS_WATER_SIZE = ZoneRenderer::TILE_SIZE / 2;

static constexpr int CROP_CELL = 16;
static constexpr int CROP_BLOCK_HEIGHT = 32;
static constexpr int CROP_TYPES = 4;
static constexpr int CROP_STAGES = 6;

static constexpr int SOURCE_TILE = 16;
static constexpr int MAX_DECORATION_SPAN = 2 * ZoneRenderer::TILE_SIZE;

DynamicTileRenderer::DynamicTileRenderer(SDL2pp::Renderer& renderer):
        crops(renderer, CROPS_SHEET_PATH),
        ores(renderer, OreCells::SHEET_PATH),
        chest(renderer, CHEST_PATH),
        furniture(renderer, DecorationCells::SHEET_PATH),
        farmland(renderer, FarmlandCells::SHEET_PATH),
        needs_water(renderer, NEEDS_WATER_PATH) {}

void DynamicTileRenderer::fill(SDL2pp::Renderer& renderer, SDL_Color color,
                               const SDL2pp::Rect& area) {
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(area);
}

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

bool DynamicTileRenderer::is_tilled_at(const Tiles& tiles, int x, int y) {
    if (x < 0 || y < 0) {
        return false;
    }
    const auto found =
            tiles.find(std::make_pair(static_cast<uint16_t>(x), static_cast<uint16_t>(y)));
    return found != tiles.end() && TileStatus(found->second.flags).tilled();
}

void DynamicTileRenderer::draw_soil(SDL2pp::Renderer& renderer, const Tiles& tiles,
                                    const TileRuntimeInfo& tile, const SDL2pp::Rect& cell) {
    const TileStatus status(tile.flags);
    if (!status.tilled()) {
        return;
    }
    const int x = tile.x_tile_position;
    const int y = tile.y_tile_position;
    const FarmlandCells::Neighbors around{.north = is_tilled_at(tiles, x, y - 1),
                                          .east = is_tilled_at(tiles, x + 1, y),
                                          .south = is_tilled_at(tiles, x, y + 1),
                                          .west = is_tilled_at(tiles, x - 1, y)};
    renderer.Copy(farmland, FarmlandCells::cell_of(status.watered(), around), cell);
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
        renderer.Copy(needs_water, SDL2pp::NullOpt,
                      SDL2pp::Rect(cell.x + cell.w - NEEDS_WATER_SIZE, cell.y, NEEDS_WATER_SIZE,
                                   NEEDS_WATER_SIZE));
    }
}

void DynamicTileRenderer::draw_ore(SDL2pp::Renderer& renderer, const TileRuntimeInfo& tile,
                                   const SDL2pp::Rect& cell) {
    const std::optional<SDL2pp::Rect> source = OreCells::cell_of(tile.sub_type);
    if (!source) {
        return;
    }
    renderer.Copy(ores, *source, cell);
}

void DynamicTileRenderer::draw_chest(SDL2pp::Renderer& renderer, const SDL2pp::Rect& cell) {
    renderer.Copy(chest, SDL2pp::NullOpt, cell);
}

void DynamicTileRenderer::draw_decoration(SDL2pp::Renderer& renderer, const TileRuntimeInfo& tile,
                                          const SDL2pp::Rect& cell) {
    const std::optional<SDL2pp::Rect> source = DecorationCells::cell_of(tile.sub_type);

    const int longest_side = std::max(source->w, source->h);
    const int target_side =
            std::min(longest_side * ZoneRenderer::TILE_SIZE / SOURCE_TILE, MAX_DECORATION_SPAN);
    const int w = source->w * target_side / longest_side;
    const int h = source->h * target_side / longest_side;
    renderer.Copy(furniture, *source,
                  SDL2pp::Rect(cell.x + (cell.w - w) / 2, cell.y + cell.h - h, w, h));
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
        case ContentType::CHEST:
            draw_chest(renderer, cell);
            break;
        case ContentType::DECORATION:
            draw_decoration(renderer, tile, cell);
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
        draw_soil(renderer, tiles, tile, cell);
        draw_content(renderer, tile, cell);
    }
}
