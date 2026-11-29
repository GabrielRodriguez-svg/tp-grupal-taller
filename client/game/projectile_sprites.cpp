#include "game/projectile_sprites.h"

#include "game/zone_renderer.h"

static constexpr double ANGLE_UP = 0.0;
static constexpr double ANGLE_RIGHT = 90.0;
static constexpr double ANGLE_DOWN = 180.0;
static constexpr double ANGLE_LEFT = 270.0;

ProjectileSprites::ProjectileSprites(SDL2pp::Renderer& renderer):
        blue(renderer, ASSETS_DIR "/entities/projectiles/blue.png"),
        green(renderer, ASSETS_DIR "/entities/projectiles/green.png") {}

double ProjectileSprites::angle_for(Direction direction) {
    switch (direction) {
        case Direction::RIGHT:
            return ANGLE_RIGHT;
        case Direction::DOWN:
            return ANGLE_DOWN;
        case Direction::LEFT:
            return ANGLE_LEFT;
        case Direction::UP:
        case Direction::NONE:
        case Direction::COUNT:
            break;
    }
    return ANGLE_UP;
}

void ProjectileSprites::draw(SDL2pp::Renderer& renderer, uint8_t sub_type, Direction direction,
                             int x, int y) {
    SDL2pp::Texture& texture = sub_type == 0 ? blue : green;

    const int width = ZoneRenderer::TILE_SIZE;
    const int height = ZoneRenderer::TILE_SIZE * texture.GetHeight() / texture.GetWidth();

    renderer.Copy(texture, SDL2pp::NullOpt,
                  SDL2pp::Rect(x - width / 2, y - height / 2, width, height), angle_for(direction));
}
