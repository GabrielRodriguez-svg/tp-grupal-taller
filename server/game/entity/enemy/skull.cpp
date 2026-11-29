#include "skull.h"

#include <algorithm>

#include "common/constants.h"
#include "common/entity/entity_flags.h"
#include "common/entity/entity_kind.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/rectangle.h"


EntityKind Skull::get_kind() const { return EntityKind::ENEMY; }

uint8_t Skull::get_subtype() const { return static_cast<uint8_t>(type); }

uint8_t Skull::flags() const { return static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_NONE); }

Rectangle Skull::local_hitbox() const {
    return Rectangle{.width = SKULL_WIDTH,
                     .height = SKULL_HEIGHT,
                     .x = position.get_x() + SKULL_OFFSET_X,
                     .y = position.get_y() + SKULL_OFFSET_Y};
}

Rectangle Skull::hitbox_at(const Position& p) const {
    return Rectangle{.width = SKULL_WIDTH,
                     .height = SKULL_HEIGHT,
                     .x = p.get_x() + SKULL_OFFSET_X,
                     .y = p.get_y() + SKULL_OFFSET_Y};
}

void Skull::set_target(const std::optional<Position>& new_target) { target = new_target; }

void Skull::update(const CollisionChecker& checker) {
    if (attack_cooldown > 0) {
        attack_cooldown -= 1;
    }

    if (!target) {
        set_new_state(EntityState::IDLE);
        return;
    }

    const float dx = target->get_x() - position.get_x();
    const float dy = target->get_y() - position.get_y();
    const float distance = std::hypot(dx, dy);

    // ya llego: se queda ahi (despues aca va el ataque)
    if (distance <= SKULL_STOP_DISTANCE) {
        set_new_state(EntityState::IDLE);
        return;
    }

    // no se pasa del objetivo
    const float step = std::min(speed * delta_time, static_cast<double>(distance));
    Position next(position.get_x() + dx / distance * step, position.get_y() + dy / distance * step);

    // flota: solo le importa no salirse del mapa, no choca con paredes
    if (checker.is_in_range(*this, next)) {
        position = next;
    }

    // direccion de dibujo: el eje dominante (y crece hacia abajo)
    if (std::abs(dx) >= std::abs(dy)) {
        direction = dx > 0 ? Direction::RIGHT : Direction::LEFT;
    } else {
        direction = dy > 0 ? Direction::DOWN : Direction::UP;
    }
    set_new_state(EntityState::WALKING);
}

uint16_t Skull::get_damage() const { return damage; }
