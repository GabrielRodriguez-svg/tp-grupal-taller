#include "game/enemy_sprites.h"

#include <filesystem>

#include "game/zone_renderer.h"

static constexpr int FRAME_DURATION_MS = 100;

struct StateFile {
    EntityState state;
    const char* name;
};

static constexpr StateFile STATE_FILES[] = {
        {EntityState::IDLE, "idle"},           {EntityState::WALKING, "walking"},
        {EntityState::ATTACKING, "attacking"}, {EntityState::HURT, "hurt"},
        {EntityState::DEAD, "death"},
};

static constexpr EnemyInfo ENEMIES[] = {
        {"skeleton", 2, 3},    {"orc", 5, 43}, {"vampire_female", 2, 3},  // vampira
        {"vampire", 2, 3},                                                // vampiro
        {"skull", 1, 2},                                                  // calavera azul
        {"skull_green", 1, 2},                                            // calavera verde
};

EnemySprites::Animation::Animation(SDL2pp::Renderer& renderer, const std::string& path,
                                   bool repeats):
        texture(renderer, path),
        frame_size(texture.GetHeight()),
        frame_count(texture.GetWidth() / texture.GetHeight()),
        repeats(repeats) {}

EnemySprites::EnemyType::EnemyType(SDL2pp::Renderer& renderer, const EnemyInfo& info):
        tile_width(info.tile_width), feet_padding(info.feet_padding) {
    for (const StateFile& file: STATE_FILES) {
        const std::string path = std::string(ASSETS_DIR "/entities/enemies/") + info.folder + "/" +
                                 file.name + ".png";
        if (std::filesystem::exists(path)) {
            const bool repeats = file.state != EntityState::DEAD;
            animations.emplace(file.state, Animation(renderer, path, repeats));
        }
    }
}

EnemySprites::EnemySprites(SDL2pp::Renderer& renderer) {
    for (const EnemyInfo& info: ENEMIES) {
        types.emplace_back(renderer, info);
    }
}

EnemySprites::Animation& EnemySprites::animation_for(EnemyType& type, EntityState state) {
    const auto found = type.animations.find(state);
    if (found == type.animations.end()) {
        return type.animations.at(EntityState::IDLE);
    }
    return found->second;
}

int EnemySprites::current_frame(const Animation& animation) {
    if (!animation.repeats) {
        return animation.frame_count - 1;
    }
    const auto since_start = Clock::now().time_since_epoch();
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(since_start);
    return (elapsed_ms.count() / FRAME_DURATION_MS) % animation.frame_count;
}

void EnemySprites::draw(SDL2pp::Renderer& renderer, uint8_t sub_type, EntityState state,
                        Direction direction, int x, int y) {
    if (sub_type >= types.size()) {
        return;
    }
    EnemyType& type = types[sub_type];
    Animation& animation = animation_for(type, state);

    const int size = type.tile_width * ZoneRenderer::TILE_SIZE;
    const int feet_offset = type.feet_padding * size / animation.frame_size;
    const bool mirrored = direction == Direction::LEFT;

    const SDL2pp::Rect source(current_frame(animation) * animation.frame_size, 0,
                              animation.frame_size, animation.frame_size);
    const SDL2pp::Rect target(x - size / 2, y + ZoneRenderer::TILE_SIZE / 2 - size + feet_offset,
                              size, size);
    renderer.Copy(animation.texture, source, target, 0.0, SDL2pp::NullOpt,
                  mirrored ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}
