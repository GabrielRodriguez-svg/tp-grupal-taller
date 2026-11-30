#ifndef __ENEMY_ATTACK_H__
#define __ENEMY_ATTACK_H__

#include <cstdint>
#include <variant>

#include "common/protocol/game/direction.h"
#include "server/game/entity/position.h"
#include "server/game/entity/rectangle.h"

struct MeleeAttack {
    Rectangle area;
    uint16_t damage;
};

struct ProjectileAttack {
    Position origin;
    Direction dir;
    float speed;
    uint16_t damage;
};

using EnemyAttack = std::variant<MeleeAttack, ProjectileAttack>;


#endif  // __ENEMY_ATTACK_H__
