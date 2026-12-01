#include "skull.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/entity/entity_state.h"
#include "common/loader/enemy_config.h"
#include "common/protocol/game/direction.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/enemy/enemy.h"
#include "server/game/entity/enemy/enemy_attack.h"
#include "server/game/entity/enemy/target_view.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/position.h"
#include "server/game/entity/rectangle.h"
#include "server/game/map/zone_location.h"

Skull::Skull(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
             EntityState state, EnemyConfig config, EnemyType skull_type):
        Enemy(std::move(location), id, std::move(position), direction, state, config, skull_type),
        flame_speed(skull_type == EnemyType::BLUE_SKULL ?
                            FLAME_BASE_SPEED :
                            FLAME_BASE_SPEED * FLAME_GREEN_SPEED_FACTOR) {}

float Skull::movement_speed() const { return SKULL_BASE_SPEED; }

float Skull::stop_distance() const { return SKULL_STOP_DISTANCE; }

float Skull::attack_range() const { return SKULL_ATTACK_RANGE; }

uint32_t Skull::attack_duration() const { return SKULL_ATTACK_DURATION; }

uint32_t Skull::attack_cooldown_ticks() const { return SKULL_ATTACK_COOLDOWN; }

uint8_t Skull::get_subtype() const { return static_cast<uint8_t>(type); }

void Skull::refresh_target_info() {
    if (!target_position) {
        dx = 0.0f;
        dy = 0.0f;
        distance = 0.0f;
        return;
    }

    dx = target_position->get_x() - position.get_x();
    dy = target_position->get_y() - position.get_y();
    distance = std::hypot(dx, dy);

    if (state == EntityState::ATTACKING || distance == 0.0f) {
        return;
    }

    if (std::abs(dx) >= std::abs(dy)) {
        direction = dx > 0 ? Direction::RIGHT : Direction::LEFT;
    } else {
        direction = dy > 0 ? Direction::DOWN : Direction::UP;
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

uint8_t Skull::flags() const { return Enemy::flags(); }

bool Skull::is_invulnerable() const { return true; }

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
    target_position = new_target;
    refresh_target_info();
}

void Skull::decide(const std::vector<TargetView>& players) {
    Enemy::decide(players);
    set_target(Enemy::target ? std::optional<Position>(Enemy::target->position) : std::nullopt);
}

void Skull::update(const CollisionChecker& checker) {
    if (attack_cooldown > 0) {
        --attack_cooldown;
    }

    if (state == EntityState::ATTACKING) {
        ++attack_state_ticks;

        if (attack_state_ticks >= attack_duration()) {
            attack_state_ticks = 0;
            set_new_state(EntityState::IDLE);
        }

        return;
    }

    if (!target_position) {
        set_new_state(EntityState::IDLE);
        return;
    }

    refresh_target_info();

    if (distance <= stop_distance()) {
        set_new_state(EntityState::IDLE);
        return;
    }

    const auto step = std::min(static_cast<double>(movement_speed()) * delta_time,
                               static_cast<double>(distance));

    const Position next(position.get_x() + dx / distance * static_cast<float>(step),
                        position.get_y() + dy / distance * static_cast<float>(step));

    const auto valid_position =
            checker.can_move_to(*this, next, EntityCollisionPolicy::NONE) ?
                    next :
                    checker.get_closest_valid_position(*this, next, EntityCollisionPolicy::NONE);
    const bool moved = valid_position.get_x() != position.get_x() ||
                       valid_position.get_y() != position.get_y();

    if (moved) {
        position = valid_position;
    }

    set_new_state(moved ? EntityState::WALKING : EntityState::IDLE);
}

std::optional<EnemyAttack> Skull::try_attack() {
    if (attack_cooldown > 0 || !target_position || state == EntityState::ATTACKING) {
        return std::nullopt;
    }

    refresh_target_info();

    if (distance > attack_range()) {
        return std::nullopt;
    }

    const auto loc_hit = local_hitbox();

    attack_cooldown = attack_cooldown_ticks();
    attack_state_ticks = 0;
    set_new_state(EntityState::ATTACKING);

    const auto flame_damage =
            type == EnemyType::GREEN_SKULL ?
                    static_cast<uint16_t>(std::min<uint32_t>(
                            static_cast<uint32_t>(Enemy::get_damage()) * FLAME_GREEN_DAMAGE_FACTOR,
                            std::numeric_limits<uint16_t>::max())) :
                    Enemy::get_damage();

    return ProjectileAttack{.origin = Position(loc_hit.x, loc_hit.y),
                            .dir = direction,
                            .speed = flame_speed,
                            .damage = flame_damage};
}
