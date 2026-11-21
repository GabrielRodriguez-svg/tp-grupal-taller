#ifndef __INTERACT_ENTITY_H__
#define __INTERACT_ENTITY_H__

#include <cstdint>

#include "../game_operations.h"

namespace ClientOp {
struct InteractEntityDTO {
    ClientOp::GameOperations operation;
    EntityID entity;

    InteractEntityDTO(const ClientOp::GameOperations& oper, const EntityID& entity):
            operation(oper), entity(entity) {}
};
}  // namespace ClientOp

#endif  // __INTERACT_ENTITY_H__
