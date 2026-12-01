#ifndef __ORC_H__
#define __ORC_H__

#include <vector>

#include "server/game/entity/enemy/enemy.h"

class Orc final: public Enemy {
protected:
    float movement_speed() const override;

    float stop_distance() const override;

    float attack_range() const override;

    uint32_t attack_duration() const override;

    uint32_t attack_cooldown_ticks() const override;

    uint32_t hurt_duration() const override;

public:
    Orc(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
        EntityState state, EnemyConfig config);

    uint8_t get_subtype() const override;
    std::vector<Drop> roll_drops(RandomGenerator& generator) const override;
};

#endif  // __ORC_H__
