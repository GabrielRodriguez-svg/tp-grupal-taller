#ifndef __VITALS_H__
#define __VITALS_H__


#include <cstdint>
class Vitals {
private:
    uint16_t life;
    uint16_t energy;
    uint16_t max_life;
    uint16_t max_energy;

public:
    Vitals(uint16_t life, uint16_t energy);

    uint16_t get_life() const;
    uint16_t get_max_life() const;
    uint16_t get_energy() const;
    uint16_t get_max_energy() const;

    void spend_energy(uint16_t amount);
    bool is_unconscious() const;
    void take_damage(uint16_t amount);
    void wake_up(bool slept_in_bed);

    double speed_multiplier() const;
    double attack_multiplier() const;

    void set_life(uint16_t value);
    void set_energy(uint16_t value);
    void increase_max_life(uint32_t amount);
    void increase_max_energy(uint32_t amount);
    void increase_maxima_by_quarter();
};

#endif  // __VITALS_H__
