#ifndef __MOVEMENT_H__
#define __MOVEMENT_H__

#include "common/protocol/game/direction.h"
#include "server/game/entity/position.h"

class Movement {
private:
public:
    Movement();

    Position calculate_next_position(const Position& position, Direction direction,
                                     double speed) const;
};

#endif  // __MOVEMENT_H__
