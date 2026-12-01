#include "enemy.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

#include "common/constants.h"
#include "common/entity/enemy_type.h"
#include "common/entity/entity_flags.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_state.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/ore_type.h"
#include "server/game/dungeon_rules.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/enemy/enemy_attack.h"
#include "server/game/entity/enemy/target_view.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/rectangle.h"
#include "server/game/inventory/item/drop.h"
#include "server/game/random_generator.h"

EntityKind Enemy::get_kind() const { return EntityKind::ENEMY; }

void Enemy::decide(const std::vector<TargetView>& players) {
    target.reset();
    target_distance = std::numeric_limits<float>::max();

    if (is_dead() || state == EntityState::ATTACKING) {
        return;
    }

    for (const auto& candidate: players) {
        const auto dx = candidate.position.get_x() - position.get_x();
        const auto dy = candidate.position.get_y() - position.get_y();
        const auto distance = std::hypot(dx, dy);

        if (distance < target_distance) {
            target = candidate;
            target_distance = distance;
        }
    }

    if (!target) {
        return;
    }

    const auto dx = target->position.get_x() - position.get_x();
    const auto dy = target->position.get_y() - position.get_y();

    if (std::abs(dx) >= std::abs(dy)) {
        direction = dx >= 0 ? Direction::RIGHT : Direction::LEFT;
    } else {
        direction = dy >= 0 ? Direction::DOWN : Direction::UP;
    }
}

void Enemy::update(const CollisionChecker& checker) {
    if (attack_cooldown > 0) {
        --attack_cooldown;
    }

    if (is_dead()) {
        const auto delay = revive_delay_ticks();

        if (delay) {
            ++state_ticks;

            if (state_ticks >= *delay) {
                revive();
            }
        }

        return;
    }

    if (blooded) {
        ++blooded_ticks;

        if (blooded_ticks >= VAMPIRE_REVIVE_DELAY) {
            blooded = false;
            blooded_ticks = 0;
        }
    }

    // Mientras está atacando, no puede realizar otras acciones.
    if (state == EntityState::ATTACKING) {
        ++state_ticks;

        if (state_ticks >= attack_duration()) {
            state_ticks = 0;
            set_new_state(EntityState::IDLE);
        }

        return;
    }

    // Mientras está herido, permanece paralizado.
    if (state == EntityState::HURT) {
        ++state_ticks;

        if (state_ticks >= hurt_duration()) {
            state_ticks = 0;
            set_new_state(EntityState::IDLE);
        }

        return;
    }

    if (!target) {
        set_new_state(EntityState::IDLE);
        return;
    }

    const auto dx = target->position.get_x() - position.get_x();
    const auto dy = target->position.get_y() - position.get_y();

    target_distance = std::hypot(dx, dy);

    if (target_distance <= stop_distance()) {
        set_new_state(EntityState::IDLE);
        return;
    }

    const auto step = std::min(static_cast<double>(movement_speed()) * delta_time,
                               static_cast<double>(target_distance));

    const Position next(position.get_x() + dx / target_distance * static_cast<float>(step),
                        position.get_y() + dy / target_distance * static_cast<float>(step));

    const auto valid_position =
            checker.can_move_to(*this, next, collision_policy()) ?
                    next :
                    checker.get_closest_valid_position(*this, next, collision_policy());

    const bool moved = valid_position.get_x() != position.get_x() ||
                       valid_position.get_y() != position.get_y();

    position = valid_position;

    set_new_state(moved ? EntityState::WALKING : EntityState::IDLE);
}

std::optional<EnemyAttack> Enemy::try_attack() {
    if (is_dead() || is_invulnerable() || attack_cooldown > 0 || !target) {
        return std::nullopt;
    }

    const auto dx = target->position.get_x() - position.get_x();
    const auto dy = target->position.get_y() - position.get_y();

    target_distance = std::hypot(dx, dy);

    if (target_distance > attack_range()) {
        return std::nullopt;
    }

    if (std::abs(dx) >= std::abs(dy)) {
        direction = dx >= 0 ? Direction::RIGHT : Direction::LEFT;
    } else {
        direction = dy >= 0 ? Direction::DOWN : Direction::UP;
    }

    attack_cooldown = attack_cooldown_ticks();
    state_ticks = 0;
    if (state != EntityState::HURT) {
        set_new_state(EntityState::ATTACKING);
    }

    Rectangle area{.width = 1.0f, .height = 1.0f, .x = position.get_x(), .y = position.get_y()};

    switch (direction) {
        case Direction::RIGHT:
            area.x += GROUND_ENEMY_WIDTH;
            break;

        case Direction::LEFT:
            area.x -= 1.0f;
            break;

        case Direction::DOWN:
            area.y += GROUND_ENEMY_HEIGHT;
            break;

        case Direction::UP:
            area.y -= 1.0f;
            break;

        case Direction::NONE:
            break;
    }

    return MeleeAttack{.area = area, .damage = get_damage()};
}

Rectangle Enemy::local_hitbox() const {
    return Rectangle{.width = GROUND_ENEMY_WIDTH,
                     .height = GROUND_ENEMY_HEIGHT,
                     .x = position.get_x() + GROUND_ENEMY_OFFSET_X,
                     .y = position.get_y() + GROUND_ENEMY_OFFSET_Y};
}

Rectangle Enemy::hitbox_at(const Position& p) const {
    return Rectangle{.width = GROUND_ENEMY_WIDTH,
                     .height = GROUND_ENEMY_HEIGHT,
                     .x = p.get_x() + GROUND_ENEMY_OFFSET_X,
                     .y = p.get_y() + GROUND_ENEMY_OFFSET_Y};
}

uint8_t Enemy::flags() const {
    uint8_t result = static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_NONE);
    if (frenzy) {
        result |= static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_FRENZY);
    }
    if (blooded) {
        result |= static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_BLOODED);
    }
    return result;
}

void Enemy::take_damage(uint16_t amount) {
    if (is_invulnerable() || is_dead() || amount == 0) {
        return;
    }

    health = amount >= health ? 0 : static_cast<uint16_t>(health - amount);

    state_ticks = 0;

    if (health == 0) {
        set_new_state(EntityState::DEAD);
    } else {
        set_new_state(EntityState::HURT);
    }
}

bool Enemy::is_invulnerable() const { return false; }

bool Enemy::is_dead() const { return !is_invulnerable() && health == 0; }

std::vector<Drop> Enemy::roll_drops(RandomGenerator& generator) const {
    if (generator.get_random_bool(DungeonRules{}.enemy_gold_drop_chance)) {
        return {{.type = ItemType::ORE,
                 .subtype = static_cast<uint8_t>(OreType::GOLD),
                 .amount = 1}};
    }
    return {};
}

std::optional<uint32_t> Enemy::revive_delay_ticks() const { return std::nullopt; }

void Enemy::revive() {
    health = max_health;
    state_ticks = 0;
    blooded_ticks = 0;
    blooded = false;
    set_new_state(EntityState::IDLE);
}

uint16_t Enemy::get_damage() const { return damage; }

uint16_t Enemy::get_health() const { return health; }

uint16_t Enemy::get_max_health() const { return max_health; }

EnemyType Enemy::get_enemy_type() const { return type; }

uint32_t Enemy::get_spawn_group_id() const { return spawn_group_id; }

void Enemy::set_spawn_group_id(uint32_t group_id) { spawn_group_id = group_id; }

std::optional<EntityID> Enemy::get_target_entity() const {
    if (!target) {
        return std::nullopt;
    }
    return target->entity;
}

void Enemy::activate_frenzy() { frenzy = true; }

void Enemy::mark_blooded() {
    blooded = true;
    blooded_ticks = 0;
    if (is_dead()) {
        state_ticks = 0;
    }
}

EntityCollisionPolicy Enemy::collision_policy() const { return EntityCollisionPolicy::NONE; }

bool Enemy::is_blooded() const { return blooded; }
