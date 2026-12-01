#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include <cstdint>

#include "common/entity/enemy_type.h"
#include "server/game/entity/entity.h"

class Projectile final: public Entity {
private:
    EnemyType type;
    float speed;
    uint16_t damage;
    bool expired = false;

public:
    Projectile(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
               EnemyType type, float speed, uint16_t damage);

    void update(const CollisionChecker& checker) override;

    EntityKind get_kind() const override;

    uint8_t get_subtype() const override;

    uint8_t flags() const override;

    bool is_obstacle() const override;

    Rectangle local_hitbox() const override;

    Rectangle hitbox_at(const Position& position) const override;

    uint16_t get_damage() const;
    bool is_expired() const;
};

#endif  // __PROJECTILE_H__
