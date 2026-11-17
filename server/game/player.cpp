#include "player.h"

#include "appearance.h"


Player::Player(const uint16_t x, const uint16_t y, Appearance&& appear, const std::string& name):
        appearance(std::move(appear)), name(name) {}


const Appearance& Player::get_appearance() const { return appearance; }
