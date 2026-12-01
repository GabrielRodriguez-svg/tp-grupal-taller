#include "projectile.h"

#include <cstdint>
#include <utility>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/entity/entity_flags.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_state.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/position.h"
#include "server/game/entity/rectangle.h"
#include "server/game/map/zone_location.h"

Projectile::Projectile(ZoneLocation&& location, EntityID id, Position&& position,
                       Direction direction, EnemyType type, float speed, uint16_t damage):
        Entity(std::move(location), id, std::move(position), direction, EntityState::WALKING),
        type(type),
        speed(speed),
        damage(damage) {}

void Projectile::update(const CollisionChecker& checker) {
    if (expired) {
        return;
    }

    float dx = PROJECTILE_NEUTRAL_AXIS_COMPONENT;
    float dy = PROJECTILE_NEUTRAL_AXIS_COMPONENT;

    switch (direction) {
        case Direction::UP:
            dy = -PROJECTILE_DIRECTION_COMPONENT;
            break;
        case Direction::DOWN:
            dy = PROJECTILE_DIRECTION_COMPONENT;
            break;
        case Direction::LEFT:
            dx = -PROJECTILE_DIRECTION_COMPONENT;
            break;
        case Direction::RIGHT:
            dx = PROJECTILE_DIRECTION_COMPONENT;
            break;
        case Direction::NONE:
            expired = true;
            return;
    }

    const auto step = static_cast<float>(speed * delta_time);
    const Position next(position.get_x() + dx * step, position.get_y() + dy * step);

    if (!checker.can_move_to(*this, next, EntityCollisionPolicy::NONE)) {
        expired = true;
        return;
    }

    position = next;
}

EntityKind Projectile::get_kind() const { return EntityKind::PROJECTILE; }

uint8_t Projectile::get_subtype() const { return static_cast<uint8_t>(type); }

uint8_t Projectile::flags() const { return static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_NONE); }

bool Projectile::is_obstacle() const { return false; }

Rectangle Projectile::local_hitbox() const {
    return Rectangle{.width = PROJECTILE_HITBOX_SIZE,
                     .height = PROJECTILE_HITBOX_SIZE,
                     .x = position.get_x(),
                     .y = position.get_y()};
}

Rectangle Projectile::hitbox_at(const Position& p) const {
    return Rectangle{.width = PROJECTILE_HITBOX_SIZE,
                     .height = PROJECTILE_HITBOX_SIZE,
                     .x = p.get_x(),
                     .y = p.get_y()};
}

uint16_t Projectile::get_damage() const { return damage; }

bool Projectile::is_expired() const { return expired; }
