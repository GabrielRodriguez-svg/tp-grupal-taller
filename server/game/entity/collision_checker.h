#ifndef __COLLISION_CHECKER_H__
#define __COLLISION_CHECKER_H__

#include "server/game/entity/entity.h"
#include "server/game/entity/position.h"
#include "server/game/world.h"

class CollisionChecker {
private:
    const World& world;

public:
    explicit CollisionChecker(const World& world): world(world) {}

    bool can_move_to(const Entity& entity, const Position& position) const;
};

#endif  // __COLLISION_CHECKER_H__
