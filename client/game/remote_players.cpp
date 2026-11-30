#include "game/remote_players.h"

#include <iterator>

#include "lobby/model/appearance.h"

RemotePlayers::RemotePlayers(SDL2pp::Renderer& renderer,
                             const CharacterRenderer& character_renderer, TextRenderer& name_text):
        renderer(renderer),
        character_renderer(character_renderer),
        name_text(name_text),
        players() {}

void RemotePlayers::enqueue(const GameState& state, const EntitySmoother& smoother,
                            const Camera& camera, int scale, DrawQueue& queue) {
    drop_departed(state);

    for (const auto& [id, entity]: state.all_entities()) {
        if (entity.kind != EntityKind::PLAYER || !entity.player_info || state.player_id() == id) {
            continue;
        }

        auto player = players.find(id);
        if (player == players.end()) {
            const Appearance appearance = to_appearance(entity.player_info->appear_dto);
            player = players.emplace(id,
                                     Remote{AnimatedCharacter(
                                                    renderer,
                                                    character_renderer.render_sheet(appearance)),
                                            NameTag(renderer, name_text, entity.player_info->name)})
                             .first;
        }

        const int x = smoother.x_of(id) - camera.x();
        const int y = smoother.y_of(id) - camera.y();

        const bool walking = entity.state == EntityState::WALKING;
        player->second.sprite.set_direction(walking ? entity.direction : Direction::NONE);
        player->second.sprite.set_state(entity.state);
        queue.add(y, [this, player, x, y, scale]() {
            player->second.sprite.draw(renderer, x, y, scale);
            player->second.name.draw(x, AnimatedCharacter::top_of(y, scale));
        });
    }
}

// private methods

void RemotePlayers::drop_departed(const GameState& state) {
    const auto& entities = state.all_entities();
    for (auto it = players.begin(); it != players.end();) {
        it = entities.count(it->first) ? std::next(it) : players.erase(it);
    }
}
