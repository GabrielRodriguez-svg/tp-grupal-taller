#ifndef __MOVE_H__
#define __MOVE_H__

#include "../game_operations.h"

#include "direction.h"

namespace ClientOp {
struct MoveDTO {
    ClientOp::GameOperations operation;
    ClientOp::Direction direction;

    MoveDTO(const ClientOp::GameOperations& oper, const ClientOp::Direction& dir):
            operation(oper), direction(dir) {}
};
}  // namespace ClientOp

#endif  // __MOVE_H__
