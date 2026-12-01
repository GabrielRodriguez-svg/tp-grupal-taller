#ifndef __COLLISION_CHECKER_H__
#define __COLLISION_CHECKER_H__

#include "server/game/entity/position.h"

#include "collision_policy.h"

class Entity;
class World;

class CollisionChecker {
private:
    const World& world;

public:
    explicit CollisionChecker(const World& world): world(world) {}

    bool can_move_to(const Entity& entity, const Position& position,
                     EntityCollisionPolicy policy) const;

    Position get_closest_valid_position(const Entity& entity, const Position& target_position,
                                        EntityCollisionPolicy policy) const;

    bool is_in_range(const Entity& entity, const Position& position) const;
};

#endif  // __COLLISION_CHECKER_H__
