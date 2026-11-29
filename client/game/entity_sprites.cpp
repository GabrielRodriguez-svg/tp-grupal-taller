#include "game/entity_sprites.h"

#include <utility>

#include "game/zone_renderer.h"

static constexpr int SOURCE_TILE = 16;
static constexpr int FRAMES_PER_ROW = 4;
static constexpr int FRAME_DURATION_MS = 150;

static constexpr SheetLayout NPC_LAYOUT = {16, 32, 0, 2, 3, 1, false};
static constexpr SheetLayout COW_LAYOUT = {32, 32, 1, 2, 0, 0, true};
static constexpr SheetLayout CHICKEN_LAYOUT = {16, 16, 0, 1, 0, 0, true};

static constexpr int NPC_COUNT = 4;

EntitySprites::Sheet::Sheet(SDL2pp::Renderer& renderer, const std::string& path,
                            const SheetLayout& layout):
        texture(renderer, path), layout(layout) {}

EntitySprites::EntitySprites(SDL2pp::Renderer& renderer):
        cow(renderer, ASSETS_DIR "/entities/animals/cow.png", COW_LAYOUT),
        chicken(renderer, ASSETS_DIR "/entities/animals/chicken.png", CHICKEN_LAYOUT) {
    for (int i = 0; i < NPC_COUNT; ++i) {
        npcs.emplace_back(renderer, ASSETS_DIR "/entities/npcs/npc_" + std::to_string(i) + ".png",
                          NPC_LAYOUT);
    }
}

EntitySprites::Sheet* EntitySprites::sheet_for(EntityKind kind, uint8_t sub_type) {
    if (kind == EntityKind::NPC && sub_type < npcs.size()) {
        return &npcs[sub_type];
    }
    if (kind == EntityKind::ANIMAL) {
        return sub_type == 0 ? &cow : &chicken;
    }
    return nullptr;
}

int EntitySprites::row_for(const SheetLayout& layout, Direction direction) {
    switch (direction) {
        case Direction::UP:
            return layout.row_up;
        case Direction::LEFT:
            return layout.row_left;
        case Direction::RIGHT:
            return layout.row_right;
        case Direction::DOWN:
        case Direction::NONE:
        case Direction::COUNT:
            break;
    }
    return layout.row_down;
}

int EntitySprites::current_frame(bool moving) {
    if (!moving) {
        return 0;
    }
    const auto since_start = Clock::now().time_since_epoch();
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(since_start);
    return (elapsed_ms.count() / FRAME_DURATION_MS) % FRAMES_PER_ROW;
}

void EntitySprites::draw(SDL2pp::Renderer& renderer, EntityKind kind, uint8_t sub_type,
                         Direction direction, bool moving, int x, int y) {
    Sheet* sheet = sheet_for(kind, sub_type);
    if (sheet == nullptr) {
        return;
    }

    const SheetLayout& layout = sheet->layout;
    const int width = layout.frame_width * ZoneRenderer::TILE_SIZE / SOURCE_TILE;
    const int height = layout.frame_height * ZoneRenderer::TILE_SIZE / SOURCE_TILE;
    const bool mirrored = layout.mirror_right && direction == Direction::RIGHT;

    const SDL2pp::Rect source(current_frame(moving) * layout.frame_width,
                              row_for(layout, direction) * layout.frame_height, layout.frame_width,
                              layout.frame_height);
    const SDL2pp::Rect target(x - width / 2, y + ZoneRenderer::TILE_SIZE / 2 - height, width,
                              height);
    renderer.Copy(sheet->texture, source, target, 0.0, SDL2pp::NullOpt,
                  mirrored ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}
