#include "game/animated_character.h"

#include <QImage>
#include <array>
#include <cstddef>

#include <SDL2/SDL.h>

#include "lobby/widgets/character_renderer.h"

static constexpr std::array<int, 4> WALK_CYCLE = {0, 1, 0, 2};
static constexpr std::chrono::milliseconds STEP_DURATION{120};

AnimatedCharacter::AnimatedCharacter(SDL2pp::Renderer& renderer, const QPixmap& sheet_pixmap):
        sheet(to_texture(renderer, sheet_pixmap)),
        row(CharacterRenderer::ROW_FRONT),
        flipped(false),
        walking(false),
        walking_since(),
        pose(CharacterPose::of(EntityState::IDLE)) {}

void AnimatedCharacter::set_direction(Direction direction) {
    switch (direction) {
        case Direction::NONE:
            walking = false;
            return;
        case Direction::UP:
            row = CharacterRenderer::ROW_BACK;
            flipped = false;
            break;
        case Direction::DOWN:
            row = CharacterRenderer::ROW_FRONT;
            flipped = false;
            break;
        case Direction::LEFT:
            row = CharacterRenderer::ROW_SIDE;
            flipped = true;
            break;
        case Direction::RIGHT:
            row = CharacterRenderer::ROW_SIDE;
            flipped = false;
            break;
    }

    if (!walking) {
        walking = true;
        walking_since = Clock::now();
    }
}

void AnimatedCharacter::set_state(EntityState state) { pose = CharacterPose::of(state); }

void AnimatedCharacter::draw(SDL2pp::Renderer& renderer, int x, int y, int scale) {
    const int width = CharacterRenderer::WIDTH;
    const int height = CharacterRenderer::HEIGHT;

    sheet.SetColorMod(pose.red, pose.green, pose.blue);
    renderer.Copy(sheet, SDL2pp::Rect(current_step() * width, row * height, width, height),
                  SDL2pp::Rect(x - width * scale / 2, y - height * scale / 2, width * scale,
                               height * scale),
                  pose.angle, SDL2pp::NullOpt, flipped ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

int AnimatedCharacter::top_of(int y, int scale) {
    return y - CharacterRenderer::HEIGHT * scale / 2;
}

// private methods

SDL2pp::Texture AnimatedCharacter::to_texture(SDL2pp::Renderer& renderer, const QPixmap& pixmap) {
    const QImage image = pixmap.toImage().convertToFormat(QImage::Format_RGBA8888);

    SDL2pp::Texture texture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC,
                            image.width(), image.height());
    texture.Update(SDL2pp::NullOpt, image.constBits(), static_cast<int>(image.bytesPerLine()));
    texture.SetBlendMode(SDL_BLENDMODE_BLEND);
    return texture;
}

int AnimatedCharacter::current_step() const {
    if (!walking) {
        return 0;
    }
    const auto ticks = (Clock::now() - walking_since) / STEP_DURATION;
    return WALK_CYCLE[static_cast<std::size_t>(ticks) % WALK_CYCLE.size()];
}
