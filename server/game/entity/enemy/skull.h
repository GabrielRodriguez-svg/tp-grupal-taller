#ifndef __SKULL_H__
#define __SKULL_H__

#include <algorithm>
#include <cstdint>
#include <optional>
#include <utility>

#include "common/entity/enemy_type.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/enemy/enemy.h"
#include "server/game/entity/player/movement.h"
#include "server/game/entity/position.h"
#include "server/game/entity/rectangle.h"

class Skull: public Entity {
private:
    EnemyType type;
    uint16_t damage;
    float speed;
    Movement movement;
    uint16_t attack_cooldown = 0;
    std::optional<Position> target;

public:
    Skull(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
          EntityState state, EnemyConfig config, float speed, EnemyType skull_type):
            Entity(std::move(location), id, std::move(position), direction, state),
            type(skull_type),
            damage(config.damage),
            speed(speed),
            movement() {}

    void set_target(const std::optional<Position>& target);

    EntityKind get_kind() const override;

    uint8_t get_subtype() const override;

    uint8_t flags() const override;

    Rectangle local_hitbox() const override;

    Rectangle hitbox_at(const Position& position) const override;

    void update(const CollisionChecker& checker) override;

    uint16_t get_damage() const;
};

#endif  // __SKULL_H__
