#include "npc.h"

#include <cstdint>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/entity/entity_flags.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_state.h"
#include "common/entity/npc_type.h"
#include "common/protocol/game/direction.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/position.h"
#include "server/game/entity/rectangle.h"
#include "server/game/map/zone_location.h"
#include "server/game/random_generator.h"


Npc::Npc(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
         EntityState state, NpcType npc, RandomGenerator& generator):
        Entity(std::move(location), id, std::move(position), direction, state),
        type(npc),
        generator(generator) {}


std::vector<Direction> Npc::random_directions() {
    std::vector<Direction> possible_directions{Direction::RIGHT, Direction::LEFT, Direction::UP,
                                               Direction::DOWN};
    generator.shuffle(possible_directions);

    return possible_directions;
}


void Npc::choose_direction(const CollisionChecker& checker) {
    auto directions = random_directions();

    for (const auto& dir: directions) {
        auto next = movement.calculate_next_position(position, dir, NPC_SPEED * delta_time);
        if (checker.can_move_to(*this, next, collision_policy())) {
            position = next;
            set_direction(dir);
            set_new_state(EntityState::WALKING);
            return;
        }
    }
    set_direction(Direction::NONE);
    set_new_state(EntityState::IDLE);
}


Rectangle Npc::local_hitbox() const {
    return Rectangle{.width = NPC_WIDTH,
                     .height = NPC_HEIGHT,
                     .x = position.get_x() + NPC_OFFSET_X,
                     .y = position.get_y() + NPC_OFFSET_Y};
}

Rectangle Npc::hitbox_at(const Position& pos) const {
    return Rectangle{.width = NPC_WIDTH,
                     .height = NPC_HEIGHT,
                     .x = pos.get_x() + NPC_OFFSET_X,
                     .y = pos.get_y() + NPC_OFFSET_Y};
}

EntityCollisionPolicy Npc::collision_policy() const { return EntityCollisionPolicy::NONE; }

void Npc::update(const CollisionChecker& checker) {
    if (interaction_paused) {
        return;
    }

    if (timer_direcion == 0) {
        timer_direcion = generator.get_random_int(30, 120);  // minimo 1 segundo máximo 4
        choose_direction(checker);

    } else {
        // todavía tiene el counter del direction; nos movemos si podemos.
        timer_direcion -= 1;

        if (direction == Direction::NONE) {
            // si no tiene dirección no hace falta que busquemos una proxima posición
            return;
        }

        auto next = movement.calculate_next_position(position, direction, NPC_SPEED * delta_time);
        if (checker.can_move_to(*this, next, collision_policy())) {
            position = next;  // sigue manteniendo su estado walking y dirección
        } else {
            // no puede caminar en esa dirección entonces no lo movemos más y reiniciamos el timer
            timer_direcion = 0;
            set_direction(Direction::NONE);
            set_new_state(EntityState::IDLE);
        }
    }
}

void Npc::set_interaction_paused(bool paused) {
    if (interaction_paused == paused) {
        return;
    }

    interaction_paused = paused;
    if (paused) {
        timer_direcion = 0;
        set_direction(Direction::NONE);
        set_new_state(EntityState::IDLE);
    }
}

EntityKind Npc::get_kind() const { return EntityKind::NPC; }

uint8_t Npc::get_subtype() const { return static_cast<uint8_t>(type); }

uint8_t Npc::flags() const { return static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_NONE); }
