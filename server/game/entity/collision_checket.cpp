#include <algorithm>
#include <cmath>
#include <cstdint>

#include "server/game/entity/position.h"
#include "server/game/map/zone_location.h"
#include "server/game/world.h"

#include "collision_checker.h"
#include "collision_policy.h"
#include "entity.h"

bool CollisionChecker::can_move_to(const Entity& entity, const Position& position,
                                   EntityCollisionPolicy policy) const {
    const auto location = entity.get_location();
    const auto hitbox = entity.hitbox_at(position);
    const auto right = hitbox.x + hitbox.width;
    const auto bottom = hitbox.y + hitbox.height;

    if (!std::isfinite(hitbox.x) || !std::isfinite(hitbox.y) || !std::isfinite(right) ||
        !std::isfinite(bottom) || hitbox.x < 0 || hitbox.y < 0 || hitbox.width <= 0 ||
        hitbox.height <= 0) {
        return false;
    }

    const auto& dimensions = world.get_zone_dimensions(location.zone, location.subzone);
    if (right > dimensions.get_width() || bottom > dimensions.get_height()) {
        return false;
    }

    const auto first_tile_x = static_cast<uint16_t>(std::floor(hitbox.x));
    const auto last_tile_x = static_cast<uint16_t>(std::ceil(hitbox.x + hitbox.width) - 1);

    const auto first_tile_y = static_cast<uint16_t>(std::floor(hitbox.y));
    const auto last_tile_y = static_cast<uint16_t>(std::ceil(hitbox.y + hitbox.height) - 1);

    // Comprobar colisiones con tiles.
    for (uint32_t y = first_tile_y; y <= last_tile_y; ++y) {
        for (uint32_t x = first_tile_x; x <= last_tile_x; ++x) {
            if (world.is_tile_blocking(location.zone, location.subzone, static_cast<uint16_t>(x),
                                       static_cast<uint16_t>(y))) {
                return false;
            }
        }
    }

    if (policy == EntityCollisionPolicy::NONE) {
        return true;
    }

    const auto obstacles =
            world.get_obstacle_hitboxes(location.zone, location.subzone, hitbox, entity.get_id());

    return std::none_of(obstacles.begin(), obstacles.end(), [&](const EntityObstacle& obstacle) {
        if (policy == EntityCollisionPolicy::IGNORE_ENEMIES && obstacle.kind == EntityKind::ENEMY) {
            return false;
        }

        return hitbox.intersects(obstacle.hitbox);
    });
}

Position CollisionChecker::get_closest_valid_position(const Entity& entity,
                                                      const Position& target_position,
                                                      EntityCollisionPolicy policy) const {
    const auto current = entity.get_position();

    constexpr double PRECISION = 0.001;

    double low = 0.0;
    double high = 1.0;

    while (high - low > PRECISION) {
        const double mid = (low + high) / 2.0;

        const double x = current.get_x() + (target_position.get_x() - current.get_x()) * mid;

        const double y = current.get_y() + (target_position.get_y() - current.get_y()) * mid;

        const Position candidate(x, y);

        if (can_move_to(entity, candidate, policy)) {
            low = mid;
        } else {
            high = mid;
        }
    }

    const double x = current.get_x() + (target_position.get_x() - current.get_x()) * low;

    const double y = current.get_y() + (target_position.get_y() - current.get_y()) * low;

    return Position(x, y);
}


bool CollisionChecker::is_in_range(const Entity& entity, const Position& position) const {
    auto location = entity.get_location();
    return world.is_in_range(location.zone, location.subzone, position.get_x_tile(),
                             position.get_y_tile());
}
