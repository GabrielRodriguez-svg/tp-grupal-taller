#include "game/trap_sprites.h"

#include "game/zone_renderer.h"

static constexpr int SOURCE_TILE = 16;
static constexpr int FRAME_DURATION_MS = 100;
static constexpr int SPIKES_SUB_TYPE = 0;

TrapSprites::Sheet::Sheet(SDL2pp::Renderer& renderer, const std::string& path):
        texture(renderer, path),
        frame_height(texture.GetHeight()),
        frame_count(texture.GetWidth() / SOURCE_TILE) {}

TrapSprites::TrapSprites(SDL2pp::Renderer& renderer):
        spikes(renderer, ASSETS_DIR "/entities/traps/spikes.png"),
        flame_right(renderer, ASSETS_DIR "/entities/traps/flame_right.png"),
        flame_left(renderer, ASSETS_DIR "/entities/traps/flame_left.png"),
        flame_down(renderer, ASSETS_DIR "/entities/traps/flame_down.png") {}

TrapSprites::Sheet& TrapSprites::sheet_for(uint8_t sub_type, Direction direction) {
    if (sub_type == SPIKES_SUB_TYPE) {
        return spikes;
    }
    switch (direction) {
        case Direction::RIGHT:
            return flame_right;
        case Direction::LEFT:
            return flame_left;
        case Direction::UP:
        case Direction::DOWN:
        case Direction::NONE:
        case Direction::COUNT:
            break;
    }
    return flame_down;
}

int TrapSprites::current_frame(const Sheet& sheet, bool active) {
    if (!active) {
        return 0;
    }
    const auto since_start = Clock::now().time_since_epoch();
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(since_start);
    return 1 + (elapsed_ms.count() / FRAME_DURATION_MS) % (sheet.frame_count - 1);
}

void TrapSprites::draw(SDL2pp::Renderer& renderer, uint8_t sub_type, EntityState state,
                       Direction direction, int x, int y) {
    Sheet& sheet = sheet_for(sub_type, direction);
    const bool active = state == EntityState::ATTACKING;
    const bool shoots_up = sub_type != SPIKES_SUB_TYPE && direction == Direction::UP;

    const int width = ZoneRenderer::TILE_SIZE;
    const int height = sheet.frame_height * ZoneRenderer::TILE_SIZE / SOURCE_TILE;
    const int top =
            shoots_up ? y + ZoneRenderer::TILE_SIZE / 2 - height : y - ZoneRenderer::TILE_SIZE / 2;

    const SDL2pp::Rect source(current_frame(sheet, active) * SOURCE_TILE, 0, SOURCE_TILE,
                              sheet.frame_height);
    renderer.Copy(sheet.texture, source, SDL2pp::Rect(x - width / 2, top, width, height), 0.0,
                  SDL2pp::NullOpt, shoots_up ? SDL_FLIP_VERTICAL : SDL_FLIP_NONE);
}
