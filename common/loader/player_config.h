#ifndef __PLAYER_CONFIG_H__
#define __PLAYER_CONFIG_H__

#include <cstdint>

struct PlayerConfig {
    uint16_t initial_health;
    uint16_t initial_energy;
    uint16_t weapon_damage;
};

#endif  // __PLAYER_CONFIG_H__
