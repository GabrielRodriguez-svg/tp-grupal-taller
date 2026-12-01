#ifndef __TRAP_H__
#define __TRAP_H__

#include <cstdint>
#include <set>

#include "../../../../common/constants.h"
#include "../../../../common/entity/entity_flags.h"
#include "../../../../common/entity/trap_type.h"
#include "../entity.h"
#include "../rectangle.h"
#include "server/game/random_generator.h"

class Trap: public Entity {
private:
    EntityKind kind = EntityKind::TRAP;
    TrapType type;
    uint32_t max_active_time = 0;
    uint32_t max_inactive_time = 0;
    uint32_t actual_time = 0;
    uint16_t damage;
    Rectangle damage_area;

    std::set<EntityID> hit_entities;

public:
    Trap(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
         EntityState state, TrapType type, uint16_t damage, Rectangle damage_area,
         RandomGenerator& generator);

    Rectangle local_hitbox() const override;

    Rectangle hitbox_at(const Position& position) const override;

    bool is_obstacle() const override;

    EntityKind get_kind() const override;

    uint8_t get_subtype() const override;

    uint8_t flags() const override;

    uint16_t get_damage() const;

    const Rectangle& get_damage_area() const;

    bool is_active() const;

    void update(const CollisionChecker&) override;

    bool try_hit(EntityID entity);
};

#endif  // __TRAP_H__
