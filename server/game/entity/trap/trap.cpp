#include "trap.h"

#include <cstdint>
#include <utility>

#include "common/constants.h"
#include "common/entity/entity_flags.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_state.h"
#include "common/entity/trap_type.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/position.h"
#include "server/game/map/zone_location.h"
#include "server/game/random_generator.h"


Trap::Trap(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
           EntityState state, TrapType type, uint16_t damage, Rectangle damage_area,
           RandomGenerator& generator):
        Entity(std::move(location), id, std::move(position), direction, state),
        type(type),
        damage(damage),
        damage_area(damage_area),
        hit_entities() {

    if (type == TrapType::FLAMETHROWER) {
        max_active_time = FLAMETHROWER_ACTIVE_TIME;
        max_inactive_time = FLAMETHROWER_INACTIVE_TIME;
    } else {
        max_active_time = SPIKES_TRAP_ACTIVE_TIME;
        max_inactive_time = SPIKES_TRAP_INACTIVE_TIME;
    }

    const auto phase_duration =
            state == EntityState::ATTACKING ? max_active_time : max_inactive_time;
    actual_time = static_cast<uint32_t>(generator.get_random_int(0, phase_duration - 1));
}

Rectangle Trap::local_hitbox() const {
    return Rectangle{
            .width = TILE_SIZE, .height = TILE_SIZE, .x = position.get_x(), .y = position.get_y()};
}

Rectangle Trap::hitbox_at(const Position& candidate) const {
    return Rectangle{.width = TILE_SIZE,
                     .height = TILE_SIZE,
                     .x = candidate.get_x(),
                     .y = candidate.get_y()};
}

bool Trap::is_obstacle() const { return false; }

EntityKind Trap::get_kind() const { return kind; }

uint8_t Trap::get_subtype() const { return static_cast<uint8_t>(type); }

uint8_t Trap::flags() const { return static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_NONE); }

uint16_t Trap::get_damage() const { return damage; }

const Rectangle& Trap::get_damage_area() const { return damage_area; }

bool Trap::is_active() const { return state == EntityState::ATTACKING; }

void Trap::update(const CollisionChecker&) {
    if (state == EntityState::ATTACKING) {
        ++actual_time;
        if (actual_time >= max_active_time) {
            set_new_state(EntityState::IDLE);
            actual_time = 0;
            hit_entities.clear();
        }

    } else {  // desactivada
        ++actual_time;
        if (actual_time >= max_inactive_time) {
            set_new_state(EntityState::ATTACKING);
            actual_time = 0;
        }
    }
}

bool Trap::try_hit(EntityID entity) {
    if (state != EntityState::ATTACKING) {
        return false;
    }

    if (hit_entities.find(entity) != hit_entities.end()) {
        return false;
    }

    hit_entities.insert(entity);
    return true;
}
