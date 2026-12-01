#ifndef __NPC_H__
#define __NPC_H__

#include <cstdint>
#include <utility>
#include <vector>

#include "../../../../common/entity/entity_kind.h"
#include "../../../../common/entity/npc_type.h"
#include "../entity.h"
#include "common/protocol/game/direction.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/player/movement.h"
#include "server/game/entity/position.h"
#include "server/game/random_generator.h"


constexpr double NPC_SPEED = 1;

class Npc: public Entity {
private:
    EntityKind kind = EntityKind::NPC;
    NpcType type;
    Movement movement;
    RandomGenerator& generator;
    uint32_t timer_direcion = 0;  // el tiempo que un npc se queda en esa dirección.
    bool interaction_paused = false;

    std::vector<Direction> random_directions();

    void choose_direction(const CollisionChecker& checker);

public:
    Npc(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
        EntityState state, NpcType npc, RandomGenerator& generator);

    Rectangle local_hitbox() const override;

    Rectangle hitbox_at(const Position& position) const override;

    EntityCollisionPolicy collision_policy() const override;

    // vacío, no hace nada. Si update se necesita, entonces se reescribe en la clase heredada
    void update(const CollisionChecker& _) override;

    void set_interaction_paused(bool paused);

    EntityKind get_kind() const override;

    uint8_t get_subtype() const override;

    uint8_t flags() const override;
};

#endif  // __NPC_H__
