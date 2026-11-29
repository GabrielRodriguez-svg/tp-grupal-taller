#ifndef __SKELETON_H__
#define __SKELETON_H__

#include <cstdint>
#include <utility>

#include "server/game/entity/enemy/enemy.h"

class Skeleton: public Enemy {
private:
    float speed;

public:
    Skeleton(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
             EntityState state, EnemyConfig config, float speed):
            Enemy(std::move(location), id, std::move(position), direction, state, config),
            speed(speed) {}

    void take_damage(uint16_t amount) override;
};

#endif  // SKELETON_H__
