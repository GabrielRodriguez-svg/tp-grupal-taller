#include "entity.h"

#include <cstdint>
#include <utility>

#include "common/entity/entity_state.h"
#include "common/protocol/game/direction.h"
#include "server/game/entity/position.h"
#include "server/game/entity/rectangle.h"
#include "server/game/map/tile_position.h"
#include "server/game/map/zone_location.h"

Entity::Entity(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
               EntityState state):
        location(std::move(location)),
        id(id),
        position(std::move(position)),
        direction(direction),
        state(state) {}


EntityID Entity::get_id() const { return id; }

const Position& Entity::get_position() const { return position; }

Position Entity::get_center_position() const {
    const auto hit = local_hitbox();

    return Position(hit.x + hit.width / 2.0f, hit.y + hit.height / 2.0f);
}

TilePosition Entity::get_tile_position() const {
    return TilePosition(static_cast<uint16_t>(position.get_x() / TILE_SIZE),
                        static_cast<uint16_t>(position.get_y() / TILE_SIZE));
}

ZoneLocation Entity::get_location() const { return location; }

Direction Entity::get_direction() const { return direction; }

EntityState Entity::get_state() const { return state; }

void Entity::set_new_state(EntityState new_state) { state = new_state; }

void Entity::set_position(Position&& new_position) { position = std::move(new_position); }

void Entity::set_direction(Direction new_direction) { direction = new_direction; }

Rectangle Entity::local_hitbox() const { return Rectangle{}; }
