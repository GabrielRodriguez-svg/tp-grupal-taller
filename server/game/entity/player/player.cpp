#include "player.h"

#include <cstdint>

#include "appearance.h"
#include "position.h"
#include "vitals.h"
#include "wallet.h"
#include "zone_location.h"

Player::Player(Position&& position, Appearance&& appear, ZoneLocation&& location,
               const std::string& name, uint32_t wallet_amount, Inventory&& inventory):
        position(std::move(position)),
        appearance(std::move(appear)),
        actual_location(std::move(location)),
        name(name),
        wallet(wallet_amount),
        inventory(std::move(inventory)),
        vitals(100, 100) {}  // luego definir bien la vida y energía


Position Player::next_position(const Direction& direction, uint32_t dt) const {
    // to do
    return position;
}


void Player::connect() { is_connected = true; }

void Player::disconnect() { is_connected = false; }

bool Player::connected() const { return is_connected; }


void Player::set_position(Position&& new_position) { position = std::move(position); }

void Player::change_zone(const TriggerTarget& target) {
    actual_location = ZoneLocation{.zone = target.get_zone(), .subzone = target.get_subzone()};
    position = Position(static_cast<float>(target.get_x()), static_cast<float>(target.get_y()));
}

const ZoneLocation& Player::get_actual_location() const { return actual_location; }

const Position& Player::get_position() const { return position; }

TilePosition Player::get_tile_position() const {
    return TilePosition(static_cast<uint16_t>(position.get_x()),
                        static_cast<uint16_t>(position.get_y()));
}

Wallet& Player::get_wallet() { return wallet; }

const Wallet& Player::get_wallet() const { return wallet; }

Vitals& Player::get_vitals() {
    return vitals;
}

const Vitals& Player::get_vitals() const {
    return vitals;
}
