#include "skull.h"

#include <algorithm>
#include <optional>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/entity/entity_flags.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_state.h"
#include "server/game/entity/enemy/enemy_attack.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/position.h"
#include "server/game/entity/rectangle.h"


void Skull::refresh_target_info() {
    if (target.has_value()) {
        dx = target->get_x() - position.get_x();
        dy = target->get_y() - position.get_y();
        distance = std::hypot(dx, dy);

        if (state != EntityState::ATTACKING) {
            if (std::abs(dx) >= std::abs(dy)) {
                direction = dx > 0 ? Direction::RIGHT : Direction::LEFT;
            } else {
                direction = dy > 0 ? Direction::DOWN : Direction::UP;
            }
        }
    } else {
        dx = 0.0f;
        dy = 0.0f;
        distance = 0.0f;
    }
}

void Skull::attack_state_tick() {
    if (state == EntityState::ATTACKING) {
        attack_state_ticks += 1;
        if (attack_state_ticks >= SKULL_ATTACK_DURATION) {
            attack_state_ticks = 0;
            set_new_state(EntityState::IDLE);
        }
    }
}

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

void Skull::set_target(const std::optional<Position>& new_target) {
    target = new_target;
    refresh_target_info();
}

void Skull::update(const CollisionChecker& checker) {
    if (attack_cooldown > 0) {
        attack_cooldown -= 1;
    }
    attack_state_tick();
    if (!target) {
        if (state != EntityState::ATTACKING) {
            set_new_state(EntityState::IDLE);
        }
        return;
    }
    refresh_target_info();
    if (state == EntityState::ATTACKING) {
        return;
    }

    // ya llego: se queda ahi (despues aca va el ataque)
    if (distance <= SKULL_STOP_DISTANCE) {
        set_new_state(EntityState::IDLE);
        return;
    }

    // no se pasa del objetivo
    const double step =
            std::min(static_cast<double>(speed) * delta_time, static_cast<double>(distance));
    Position next(position.get_x() + dx / distance * static_cast<float>(step),
                  position.get_y() + dy / distance * static_cast<float>(step));

    // flota: solo le importa no salirse del mapa, no choca con paredes
    if (checker.is_in_range(*this, next)) {
        position = next;
    }

    set_new_state(EntityState::WALKING);
}

std::optional<EnemyAttack> Skull::try_attack() {
    if (attack_cooldown > 0 || !target.has_value()) {
        return std::nullopt;
    }
    if (distance > SKULL_ATTACK_RANGE) {
        return std::nullopt;
    }

    auto loc_hit = local_hitbox();
    attack_cooldown = SKULL_ATTACK_COOLDOWN;
    set_new_state(EntityState::ATTACKING);
    attack_state_ticks = 0;

    return ProjectileAttack{.origin = Position(loc_hit.x, loc_hit.y),
                            .dir = direction,
                            .speed = flame_speed,
                            .damage = damage};
}


uint16_t Skull::get_damage() const { return damage; }
