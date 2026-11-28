#ifndef __MOVE_H__
#define __MOVE_H__

#include "../direction.h"


struct MoveDTO {
    Direction direction = Direction::NONE;

    MoveDTO() = default;

    explicit MoveDTO(const Direction& dir): direction(dir) {}
};

#endif  // __MOVE_H__
