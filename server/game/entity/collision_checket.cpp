#include <algorithm>
#include <cmath>
#include <cstdint>

#include "server/game/entity/position.h"
#include "server/game/map/zone_location.h"
#include "server/game/world.h"

#include "collision_checker.h"
#include "entity.h"

bool CollisionChecker::can_move_to(const Entity& entity, const Position& position,
                                   bool check_entity_obstacles) const {
    auto location = entity.get_location();
    auto tentative_hitbox = entity.hitbox_at(position);

    if (tentative_hitbox.x < 0 || tentative_hitbox.y < 0) {
        return false;
    } else if (tentative_hitbox.width <= 0 || tentative_hitbox.height <= 0) {
        return false;
    }

    auto first_tile_x = static_cast<uint16_t>(floor(tentative_hitbox.x));
    auto last_tile_x = static_cast<uint16_t>(ceil(tentative_hitbox.x + tentative_hitbox.width) - 1);

    auto first_tile_y = static_cast<uint16_t>(floor(tentative_hitbox.y));
    auto last_tile_y =
            static_cast<uint16_t>(ceil(tentative_hitbox.y + tentative_hitbox.height) - 1);

    /* Verificamos que ningún tile esté bloqueado */
    for (int y = first_tile_y; y <= last_tile_y; y++) {
        for (int x = first_tile_x; x <= last_tile_x; x++) {
            if (world.is_tile_blocking(location.zone, location.subzone, x, y)) {
                return false;
            }
        }
    }

    if (!check_entity_obstacles) {
        return true;
    }

    auto hitboxes_received = world.get_obstacle_hitboxes(location.zone, location.subzone,
                                                         tentative_hitbox, entity.get_id());
    // debe cumplirse con todas las hitboxes cercanas, no colisionar con ninguna
    return std::all_of(hitboxes_received.begin(), hitboxes_received.end(),
                       [&tentative_hitbox](const Rectangle& hitbox) {
                           auto left = tentative_hitbox.x;
                           auto right = left + tentative_hitbox.width;
                           auto top = tentative_hitbox.y;
                           auto bottom = top + tentative_hitbox.height;

                           auto other_left = hitbox.x;
                           auto other_right = other_left + hitbox.width;
                           auto other_top = hitbox.y;
                           auto other_bottom = other_top + hitbox.height;

                           bool overlap_x = right > other_left && left < other_right;
                           bool overlap_y = bottom > other_top && top < other_bottom;

                           return !(overlap_x && overlap_y);
                       });
}

Position CollisionChecker::get_closest_valid_position(const Entity& entity,
                                                      const Position& target_position) const {
    auto current_position = entity.get_position();
    constexpr double PRECISION = 0.001;

    double low = 0.0;
    double high = 1.0;

    while ((high - low) > PRECISION) {
        double mid = (low + high) / 2.0;

        double x = current_position.get_x() +
                   (target_position.get_x() - current_position.get_x()) * mid;

        double y = current_position.get_y() +
                   (target_position.get_y() - current_position.get_y()) * mid;

        Position candidate(x, y);

        if (can_move_to(entity, candidate)) {
            low = mid;
        } else {
            high = mid;
        }
    }

    double x =
            current_position.get_x() + (target_position.get_x() - current_position.get_x()) * low;

    double y =
            current_position.get_y() + (target_position.get_y() - current_position.get_y()) * low;

    return Position(x, y);
}


bool CollisionChecker::is_in_range(const Entity& entity, const Position& position) const {
    auto location = entity.get_location();
    return world.is_in_range(location.zone, position.get_x_tile(), position.get_y_tile());
}
