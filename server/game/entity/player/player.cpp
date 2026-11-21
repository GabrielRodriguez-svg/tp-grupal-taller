#include "player.h"

#include "appearance.h"
#include "wallet.h"


Player::Player(ZoneLocation&& location, EntityID id, Position&& position, Direction direction,
               EntityState state, Appearance&& appear, const std::string& name,
               uint32_t wallet_amount, Inventory&& inventory):
        Entity(std::move(location), id, std::move(position), direction, state),
        appearance(std::move(appear)),
        name(name),
        wallet(100),
        vitals(100, 100),
        inventory(std::move(inventory)) {}


Position Player::next_position(const Direction& direction, uint32_t dt) const {
    // to do
    return position;
}

void Player::connect() { is_connected = true; }

void Player::disconnect() { is_connected = false; }

bool Player::connected() const { return is_connected; }

void Player::change_zone(const TriggerTarget& target) {
    location = ZoneLocation{.zone = target.get_zone(), .subzone = target.get_subzone()};
    position = Position(static_cast<float>(target.get_x()), static_cast<float>(target.get_y()));
}

const ZoneLocation& Player::get_actual_location() const { return location; }

Wallet& Player::get_wallet() { return wallet; }

const Wallet& Player::get_wallet() const { return wallet; }
