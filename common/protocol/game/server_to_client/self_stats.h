#ifndef __SELF_STATS_H__
#define __SELF_STATS_H__

#include <cstdint>

struct SelfStatsDTO {
    uint16_t actual_health;
    uint16_t max_health;
    uint16_t actual_energy;
    uint16_t max_energy;
    uint32_t actual_coins;

    SelfStatsDTO(const uint16_t& actual_health, const uint16_t& max_health,
                 const uint16_t& actual_energy, const uint16_t& max_energy,
                 const uint32_t& actual_coins):
            actual_health(actual_health),
            max_health(max_health),
            actual_energy(actual_energy),
            max_energy(max_energy),
            actual_coins(actual_coins) {}
};

#endif  // __SELF_STATS_H__
