#ifndef __INTERACT_ENTITY_H__
#define __INTERACT_ENTITY_H__


#include "../game_operations.h"

struct InteractEntityDTO {
    EntityID entity;

    explicit InteractEntityDTO(const EntityID& entity): entity(entity) {}
};

#endif  // __INTERACT_ENTITY_H__
