#ifndef __NPC_H__
#define __NPC_H__

#include "../../../../common/entity/entity_kind.h"
#include "../../../../common/entity/npc_type.h"
#include "../entity.h"


class Npc: Entity {
private:
    EntityKind kind = EntityKind::NPC;
    NpcType type;

public:
    Npc(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
        EntityState state);
};

#endif  // __NPC_H__
