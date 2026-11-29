#include "player.h"

#include <cstdint>

#include "common/constants.h"
#include "server/game/entity/rectangle.h"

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
        vitals(std::move(vitals)) {}


Position Player::next_position(const Direction& direction, uint32_t dt) const {
    // to do
    return position;
}

void Player::connect() { is_connected = true; }

void Player::disconnect() { is_connected = false; }

bool Player::connected() const { return is_connected; }


void Player::subscribe() { subscribed = true; }

void Player::unsubscribe() { subscribed = false; }

bool Player::subscribed_to_world_map() const { return subscribed; }

void Player::change_zone(const TriggerTarget& target) {
    location = ZoneLocation{.zone = target.get_zone(), .subzone = target.get_subzone()};
    position = Position(static_cast<float>(target.get_x()), static_cast<float>(target.get_y()));
}

const ZoneLocation& Player::get_actual_location() const { return location; }

Wallet& Player::get_wallet() { return wallet; }

const Wallet& Player::get_wallet() const { return wallet; }

Inventory& Player::get_inventory() { return inventory; }

const Inventory& Player::get_inventory() const { return inventory; }

Vitals& Player::get_vitals() {
    return vitals;
}

const Vitals& Player::get_vitals() const {
    return vitals;
}
Rectangle Player::local_hitbox() const {
    return Rectangle{.width = PLAYER_WIDTH,
                     .height = PLAYER_HEIGHT,
                     .x = position.get_x() + PLAYER_OFFSET_X,
                     .y = position.get_y() + PLAYER_OFFSET_Y};
}

EntityKind Player::get_kind() const { return EntityKind::PLAYER; }

uint8_t Player::get_subtype() const { return 0; }

uint8_t Player::flags() const { return static_cast<uint8_t>(EntityFlags::ENTITY_FLAG_NONE); }

Player::~Player() {}
