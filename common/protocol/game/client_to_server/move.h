#ifndef __MOVE_H__
#define __MOVE_H__

#include "../direction.h"
#include "../game_operations.h"

namespace ClientOp {
struct MoveDTO {
    ClientOp::GameOperations operation;
    Direction direction;

    MoveDTO(const ClientOp::GameOperations& oper, const Direction& dir):
            operation(oper), direction(dir) {}
};
}  // namespace ClientOp

#endif  // __MOVE_H__
