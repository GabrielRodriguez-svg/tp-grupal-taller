#ifndef __VAMPIRE_H__
#define __VAMPIRE_H__

#include <cstdint>
#include <optional>

#include "enemy.h"

class Vampire final: public Enemy {
protected:
    float movement_speed() const override;

    float stop_distance() const override;

    float attack_range() const override;

    uint32_t attack_duration() const override;

    uint32_t attack_cooldown_ticks() const override;

    uint32_t hurt_duration() const override;

public:
    Vampire(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
            EntityState state, EnemyConfig config, EnemyType vampire_type);

    uint8_t get_subtype() const override;

    uint16_t get_damage() const override;

    std::optional<uint32_t> revive_delay_ticks() const override;
};

#endif  // __VAMPIRE_H__
