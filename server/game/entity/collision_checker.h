#ifndef __COLLISION_CHECKER_H__
#define __COLLISION_CHECKER_H__

#include "server/game/entity/position.h"
#include "server/game/world.h"


class Entity;

class CollisionChecker {
private:
    const World& world;

public:
    explicit CollisionChecker(const World& world): world(world) {}

    bool can_move_to(const Entity& entity, const Position& position) const;

    Position get_closest_valid_position(const Entity& entity,
                                        const Position& target_position) const;
};

#endif  // __COLLISION_CHECKER_H__
