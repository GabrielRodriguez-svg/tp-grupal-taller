#include "game/house_renderer.h"

#include "game/zone_renderer.h"

static constexpr const char* CABINS_PATH = ASSETS_DIR "/tiles/Cabins.png";

static constexpr int SOURCE_TILE = 16;
static constexpr int SOURCE_COL = 0;
static constexpr int SOURCE_ROW = 35;
static constexpr int SOURCE_COLS = 5;
static constexpr int SOURCE_ROWS = 7;

static constexpr int OVERHANG_TILES = 3;

HouseRenderer::HouseRenderer(SDL2pp::Renderer& renderer):
        renderer(renderer), cabins(renderer, CABINS_PATH) {}

void HouseRenderer::enqueue(const std::vector<HouseArea>& houses, const Camera& camera,
                            DrawQueue& queue) {
    const int size = ZoneRenderer::TILE_SIZE;
    const SDL2pp::Rect source(SOURCE_COL * SOURCE_TILE, SOURCE_ROW * SOURCE_TILE,
                              SOURCE_COLS * SOURCE_TILE, SOURCE_ROWS * SOURCE_TILE);

    for (const HouseArea& house: houses) {
        const SDL2pp::Rect target(house.col * size - camera.x(),
                                  (house.row - OVERHANG_TILES) * size - camera.y(),
                                  house.cols * size, (house.rows + OVERHANG_TILES) * size);
        const int base_y = (house.row + house.rows) * size - camera.y();
        queue.add(base_y, [this, source, target]() { renderer.Copy(cabins, source, target); });
    }
}
