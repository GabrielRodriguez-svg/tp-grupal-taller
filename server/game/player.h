#ifndef __PLAYER_H__
#define __PLAYER_H__

#include <cstdint>
#include <string>
#include <utility>

#include "appearance.h"
// #include "position.h"

class Player {
private:
    // Position position;
    Appearance appearance;
    std::string name;

public:
    Player(const uint16_t x, const uint16_t y, Appearance&& appear, const std::string& name);

    const Appearance& get_appearance() const;
};

#endif  // __PLAYER_H__
