#ifndef __ENTITY_REMOVED_H__
#define __ENTITY_REMOVED_H__

#include "../../../entity/entity_removed_reason.h"
#include "../game_operations.h"

struct EntityRemovedDTO {
    EntityID entity;
    EntityRemovedReason reason;
};

#endif  // __ENTITY_REMOVED_H__
