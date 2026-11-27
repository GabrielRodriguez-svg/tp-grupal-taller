#ifndef __TRAP_H__
#define __TRAP_H__

#include <cstdint>
#include <random>
#include <set>

#include "../../../../common/constants.h"
#include "../../../../common/entity/entity_flags.h"
#include "../../../../common/entity/trap_type.h"
#include "../entity.h"

class Trap: Entity {
private:
    EntityKind kind = EntityKind::TRAP;
    TrapType type;
    uint32_t max_active_time;
    uint32_t max_inactive_time;
    uint32_t actual_time;
    uint32_t damage;

    std::set<EntityID> hitted_entities;

public:
    Trap(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
         EntityState state, TrapType type, uint32_t damage, const std::mt19937& generator);

    EntityKind get_kind() const override;

    uint8_t get_subtype() const override;

    uint8_t flags() const override;

    uint32_t get_damage() const;

    void update(uint32_t) override;

    // trata de atacar a la entidad
    // si ya fue atacada no se ataca nuevamente.
    bool try_hit(EntityID entity);
};

#endif  // __TRAP_H__
