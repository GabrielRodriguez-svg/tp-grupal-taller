#include "game/remote_players.h"

#include <iterator>

#include "lobby/model/appearance.h"

RemotePlayers::RemotePlayers(SDL2pp::Renderer& renderer,
                             const CharacterRenderer& character_renderer):
        renderer(renderer), character_renderer(character_renderer), sprites() {}

void RemotePlayers::draw(const GameState& state, const Camera& camera, int scale) {
    drop_departed(state);

    for (const auto& [id, entity]: state.all_entities()) {
        if (entity.kind != EntityKind::PLAYER || !entity.player_info || state.player_id() == id) {
            continue;
        }

        auto sprite = sprites.find(id);
        if (sprite == sprites.end()) {
            const Appearance appearance = to_appearance(entity.player_info->appear_dto);
            sprite = sprites.emplace(id,
                                     AnimatedCharacter(renderer,
                                                       character_renderer.render_sheet(appearance)))
                             .first;
        }

        const bool walking = entity.state == EntityState::WALKING;
        sprite->second.set_direction(walking ? entity.direction : Direction::NONE);
        sprite->second.draw(renderer, GameState::to_pixels(entity.x_position) - camera.x(),
                            GameState::to_pixels(entity.y_position) - camera.y(), scale);
    }
}

// private methods

void RemotePlayers::drop_departed(const GameState& state) {
    const auto& entities = state.all_entities();
    for (auto it = sprites.begin(); it != sprites.end();) {
        it = entities.count(it->first) ? std::next(it) : sprites.erase(it);
    }
}
