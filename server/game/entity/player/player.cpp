#include "player.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/constants.h"
#include "common/entity/entity_flags.h"
#include "common/entity/entity_kind.h"
#include "common/entity/entity_state.h"
#include "common/loader/trigger_target.h"
#include "common/protocol/game/direction.h"
#include "common/protocol/game/game_operations.h"
#include "common/protocol/inventory/item_info.h"
#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/quality.h"
#include "server/game/action_result_game.h"
#include "server/game/context.h"
#include "server/game/entity/collision_checker.h"
#include "server/game/entity/entity.h"
#include "server/game/entity/player/movement.h"
#include "server/game/entity/position.h"
#include "server/game/entity/rectangle.h"
#include "server/game/inventory/inventory.h"
#include "server/game/inventory/inventory_status.h"
#include "server/game/inventory/item/item.h"
#include "server/game/map/zone_location.h"

#include "appearance.h"
#include "vitals.h"
#include "wallet.h"


Player::Player(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
               EntityState state, Appearance&& appear, const std::string& name,
               uint32_t wallet_amount, Inventory&& inventory, Vitals&& vitals):
        Entity(std::move(location), id, std::move(position), direction, state),
        appearance(std::move(appear)),
        name(name),
        wallet(wallet_amount),
        inventory(std::move(inventory)),
        vitals(std::move(vitals)),
        movement() {}

bool Player::has_energy_for(uint16_t amount) const { return vitals.get_energy() >= amount; }

void Player::hurt() {
    actual_state_duration = 0;
    set_new_state(EntityState::HURT);
}

void Player::handle_attack_state() {
    if (state == EntityState::ATTACKING) {
        actual_state_duration += 1;
        if (actual_state_duration >= PLAYER_ATTACK_DURATION) {
            actual_state_duration = 0;
            set_new_state(EntityState::IDLE);
        }
    }
}

void Player::handle_hurt_state() {
    if (state == EntityState::HURT) {
        actual_state_duration += 1;
        if (actual_state_duration >= PLAYER_HURT_DURATION) {
            actual_state_duration = 0;
            set_new_state(EntityState::IDLE);
        }
    }
}

void Player::handle_using_tool_state() {
    if (state == EntityState::USING_TOOL) {
        actual_state_duration += 1;
        if (actual_state_duration >= PLAYER_USING_TOOL_DURATION) {
            actual_state_duration = 0;
            set_new_state(EntityState::IDLE);
        }
    }
}

void Player::update_timed_states() {
    handle_attack_state();
    handle_hurt_state();
    handle_using_tool_state();
}

void Player::update_movement_state(const CollisionChecker& collision_checker) {
    if (direction == Direction::NONE) {
        if (state == EntityState::WALKING) {
            set_new_state(EntityState::IDLE);
        }
        return;
    }

    auto speed = BASE_SPEED * vitals.speed_multiplier();
    auto next = movement.calculate_next_position(position, direction, speed * delta_time);
    if (collision_checker.can_move_to(*this, next, EntityCollisionPolicy::NONE)) {
        position = next;
    } else {
        position = collision_checker.get_closest_valid_position(*this, next,
                                                                EntityCollisionPolicy::NONE);
    }

    if (state != EntityState::ATTACKING && state != EntityState::HURT &&
        state != EntityState::USING_TOOL) {
        set_new_state(EntityState::WALKING);
    }
}

void Player::connect() { is_connected = true; }

void Player::disconnect() { is_connected = false; }

bool Player::connected() const { return is_connected; }

void Player::subscribe() { subscribed = true; }

void Player::unsubscribe() { subscribed = false; }

bool Player::subscribed_to_world_map() const { return subscribed; }


bool Player::can_attack(uint16_t energy_cost) const {
    return (state == EntityState::IDLE || state == EntityState::WALKING) && attack_cooldown == 0 &&
           has_energy_for(energy_cost);
}

void Player::start_attack() {
    actual_state_duration = 0;
    set_new_state(EntityState::ATTACKING);
    attack_cooldown = PLAYER_ATTACK_COOLDOWN;
}

bool Player::can_use_tool(uint16_t energy_cost) const {
    return (state == EntityState::IDLE || state == EntityState::WALKING) &&
           has_energy_for(energy_cost);
}

void Player::start_using_tool() {
    actual_state_duration = 0;
    set_new_state(EntityState::USING_TOOL);
}


bool Player::is_unconscious() const { return vitals.is_unconscious(); }

void Player::wake_up(bool slept_in_bed) {
    set_new_state(EntityState::IDLE);
    vitals.wake_up(slept_in_bed);
}

void Player::spend_energy(uint16_t amount) { vitals.spend_energy(amount); }

void Player::take_damage(uint16_t amount) {
    vitals.take_damage(amount);

    if (!vitals.is_unconscious()) {
        hurt();
    }
}

void Player::change_zone(const TriggerTarget& target) {
    location = ZoneLocation{.zone = target.get_zone(), .subzone = target.get_subzone()};
    position = Position(static_cast<float>(target.get_x()), static_cast<float>(target.get_y()));
}

bool Player::is_sleeping() const { return state == EntityState::SLEEPING; }

void Player::start_sleeping() {
    if (vitals.is_unconscious()) {
        return;
    }
    direction = Direction::NONE;
    actual_state_duration = 0;
    set_new_state(EntityState::SLEEPING);
}


void Player::recover_from_unconscious() {
    vitals.set_life(vitals.get_max_life() / 2);
    vitals.set_energy(vitals.get_max_energy() / 2);

    actual_state_duration = 0;
    set_new_state(EntityState::IDLE);
}

void Player::recover_from_sleep() {
    vitals.set_life(vitals.get_max_life());
    vitals.set_energy(vitals.get_max_energy());

    actual_state_duration = 0;
    set_new_state(EntityState::IDLE);
}


bool Player::is_inventory_full() const { return inventory.is_full(); }

bool Player::can_put_in(const ItemType type, const uint8_t subtype, const Quality quality) {
    return inventory.can_put_in(ItemInfo{.item_type = static_cast<uint8_t>(type),
                                         .subtype = subtype,
                                         .quality = static_cast<uint8_t>(quality)});
}

InventoryResponse Player::add_item(std::unique_ptr<Item>&& item, uint32_t amount_to_stack) {
    return inventory.add_item(std::move(item), amount_to_stack);
}

InventoryResponse Player::add_item_at_index(std::unique_ptr<Item>&& item, uint8_t slot_idx,
                                            uint32_t amount_to_stack) {
    return inventory.add_item_at_index(std::move(item), slot_idx, amount_to_stack);
}

std::pair<std::unique_ptr<Item>, uint16_t> Player::take_out_item(uint8_t slot_idx,
                                                                 uint16_t amount) {
    return inventory.take_out_item(slot_idx, amount);
}

ActionResultGame Player::use_item(const uint8_t slow_idx, TilePosition& position, World& world) {
    auto context = Context(*this, world, position);
    return inventory.use_item(slow_idx, context);
}

InventoryResponse Player::swap_slots(const uint8_t slot_a, const uint8_t slot_b) {
    return inventory.swap_slots(slot_a, slot_b);
}

std::vector<SlotInfo> Player::inventory_slots() { return inventory.list_items(); }

const Appearance& Player::get_appearance() const { return appearance; }

const std::string& Player::get_name() const { return name; }

const ZoneLocation& Player::get_actual_location() const { return location; }

void Player::interact_entity(EntityID id_) { last_entity_interacted = id_; }

bool Player::spend_coins(uint16_t coins) { return wallet.deduct_amount(coins); }

void Player::add_coins(uint16_t coins) { wallet.add_amount(coins); }

uint32_t Player::get_actual_coins() const { return wallet.get_amount(); }

void Player::increase_vitals_by_quarter() { vitals.increase_maxima_by_quarter(); }

const Vitals& Player::get_vitals() const { return vitals; }

Inventory& Player::get_inventory() { return inventory; }

const Inventory& Player::get_inventory() const { return inventory; }

Vitals& Player::get_vitals() { return vitals; }

Wallet& Player::get_wallet() { return wallet; }

const Wallet& Player::get_wallet() const { return wallet; }

Rectangle Player::local_hitbox() const {
    return Rectangle{.width = PLAYER_WIDTH,
                     .height = PLAYER_HEIGHT,
                     .x = position.get_x(),
                     .y = position.get_y()};
}

Rectangle Player::hitbox_at(const Position& tentative_position) const {
    return Rectangle{.width = PLAYER_WIDTH,
                     .height = PLAYER_HEIGHT,
                     .x = tentative_position.get_x(),
                     .y = tentative_position.get_y()};
}

void Player::update(const CollisionChecker& collision_checker) {
    /* No importa en qué estado esté, su cooldown siempre baja*/
    if (attack_cooldown > 0) {
        attack_cooldown -= 1;
    }

    /* Maneja todas las primeras acciones */
    if (vitals.is_unconscious()) {
        if (state != EntityState::UNCONSCIOUS) {
            set_new_state(EntityState::UNCONSCIOUS);
        }
        return;
    }
    if (state == EntityState::SLEEPING) {
        return;
    }

    const bool should_pause_movement = state == EntityState::ATTACKING ||
                                       state == EntityState::HURT ||
                                       state == EntityState::USING_TOOL;
    update_timed_states();
    if (should_pause_movement) {
        return;
    }

    update_movement_state(collision_checker);
}

EntityKind Player::get_kind() const { return EntityKind::PLAYER; }

uint8_t Player::get_subtype() const { return 0; }

uint8_t Player::flags() const { return static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_NONE); }

Player::~Player() {}
