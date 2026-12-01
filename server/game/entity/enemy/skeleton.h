#ifndef __SKELETON_H__
#define __SKELETON_H__

#include <optional>

#include "server/game/entity/enemy/enemy.h"

class Skeleton: public Enemy {
protected:
    float movement_speed() const override;

    float stop_distance() const override;

    float attack_range() const override;

    uint32_t attack_duration() const override;

    uint32_t attack_cooldown_ticks() const override;

    uint32_t hurt_duration() const override;

public:
    Skeleton(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
             EntityState state, EnemyConfig config);

    uint8_t get_subtype() const override;
    std::optional<uint32_t> revive_delay_ticks() const override;
};

#endif  // SKELETON_H__
