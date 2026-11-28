#include "trap.h"

#include <cstdint>
#include <random>
#include <utility>


Trap::Trap(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
           EntityState state, TrapType type, uint32_t damage, const std::mt19937& generator):
        Entity(std::move(location), id, std::move(position), direction, state),
        type(type),
        damage(damage),
        hitted_entities() {

    if (type == TrapType::FLAMETHROWER) {
        max_active_time = FLAMETHROWER_ACTIVE_TIME;
        max_inactive_time = FLAMETHROWER_INACTIVE_TIME;
    } else {
        max_active_time = SPIKES_TRAP_ACTIVE_TIME;
        max_inactive_time = SPIKES_TRAP_INACTIVE_TIME;
    }

    std::uniform_int_distribution<int> dist(0, max_inactive_time);
    actual_time = static_cast<uint32_t>(dist(generator));
}

EntityKind Trap::get_kind() const { return kind; }

uint8_t Trap::get_subtype() const { return static_cast<uint8_t>(type); }

uint8_t Trap::flags() const { return static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_NONE); }

uint32_t Trap::get_damage() const { return damage; }

void Trap::update(uint32_t) {
    actual_time += 1;

    if (state == EntityState::ATTACKING) {
        if (actual_time >= max_active_time) {
            set_new_state(EntityState::IDLE);
            actual_time = 0;
            hitted_entities.clear();
        }

    } else {  // desactivada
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

    if (hitted_entities.find(entity) != hitted_entities.end()) {
        return false;
    }

    hitted_entities.insert(entity);
    return true;
}
