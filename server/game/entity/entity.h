#ifndef __ENTITY_H__
#define __ENTITY_H__

#include <cstdint>
#include <utility>

#include "../../../common/entity/entity_kind.h"
#include "../../../common/entity/entity_state.h"
#include "../../../common/protocol/game/direction.h"
#include "../map/tile_position.h"
#include "../map/zone_location.h"

#include "collision_checker.h"
#include "position.h"
#include "rectangle.h"

// necesario para expresar la velocidad en tiles por segundo
static constexpr double delta_time = std::chrono::duration<double>(TICK_PERIOD).count();

using EntityID = uint16_t;

class Entity {
protected:
    ZoneLocation location;
    EntityID id;
    Position position;
    Direction direction;
    EntityState state;

public:
    Entity(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
           EntityState state);

    EntityID get_id() const;

    const Position& get_position() const;

    Position get_center_position() const;

    TilePosition get_tile_position() const;

    ZoneLocation get_location() const;

    Direction get_direction() const;

    EntityState get_state() const;

    // por default es true, si hay alguna entidad que no
    // sea obstáculo entonces se reescribe en esa clase
    virtual bool is_obstacle() const { return true; }

    void set_new_state(EntityState state);

    void set_position(Position&& position);

    void set_direction(Direction direction);

    virtual Rectangle local_hitbox() const = 0;

    virtual Rectangle hitbox_at(const Position& position) const = 0;

    // vacío, no hace nada. Si update se necesita, entonces se reescribe en la clase heredada
    virtual void update(const CollisionChecker&) {}

    virtual EntityKind get_kind() const = 0;

    virtual uint8_t get_subtype() const = 0;

    virtual uint8_t flags() const = 0;

    virtual EntityCollisionPolicy collision_policy() const { return EntityCollisionPolicy::ALL; }

    virtual ~Entity() = default;
};

#endif  // __ENTITY_H__
