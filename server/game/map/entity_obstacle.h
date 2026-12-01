#ifndef __ENTITY_OBSTACLE_H__
#define __ENTITY_OBSTACLE_H__

#include "common/entity/entity_kind.h"
#include "server/game/entity/rectangle.h"

struct EntityObstacle {
    EntityKind kind;
    Rectangle hitbox;
};


#endif  // __ENTITY_OBSTACLE_H__
