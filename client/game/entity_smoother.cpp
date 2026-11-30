#include "game/entity_smoother.h"

#include <SDL2/SDL.h>

EntitySmoother::EntitySmoother(): positions(), last_update_ms(SDL_GetTicks()) {}

void EntitySmoother::update(const GameState& state) {
    const uint32_t now = SDL_GetTicks();
    const double elapsed_ms = static_cast<double>(now - last_update_ms);
    last_update_ms = now;

    forget_departed(state);
    for (const auto& [id, entity]: state.all_entities()) {
        const int target_x = GameState::to_pixels(entity.x_position);
        const int target_y = GameState::to_pixels(entity.y_position);

        auto found = positions.find(id);
        if (found == positions.end()) {
            positions.emplace(id, SmoothedPosition(target_x, target_y));
        } else {
            found->second.follow(target_x, target_y, elapsed_ms);
        }
    }
}

int EntitySmoother::x_of(EntityID id) const { return positions.at(id).x(); }

int EntitySmoother::y_of(EntityID id) const { return positions.at(id).y(); }

// private methods

void EntitySmoother::forget_departed(const GameState& state) {
    const auto& entities = state.all_entities();
    for (auto it = positions.begin(); it != positions.end();) {
        it = entities.count(it->first) ? std::next(it) : positions.erase(it);
    }
}
