#include "vitals.h"

#include <algorithm>
#include <cstdint>
#include <limits>

namespace {
constexpr uint16_t LOW_ENERGY_PERCENT = 10;
constexpr double LOW_ENERGY_SPEED = 0.5;
}  // namespace

namespace {
constexpr uint16_t LOW_LIFE_PERCENT = 20;
constexpr double LOW_LIFE_ATTACK = 0.5;
}  // namespace


Vitals::Vitals(uint16_t life, uint16_t energy):
        life(life), energy(energy), max_life(life), max_energy(energy) {}

uint16_t Vitals::get_life() const { return life; }

uint16_t Vitals::get_max_life() const { return max_life; }

uint16_t Vitals::get_energy() const { return energy; }

uint16_t Vitals::get_max_energy() const { return max_energy; }

void Vitals::spend_energy(uint16_t amount) {

    if (energy <= amount) {
        energy = 0;
        return;
    }
    energy -= amount;
}

bool Vitals::is_unconscious() const { return energy == 0 || life == 0; }

double Vitals::speed_multiplier() const {
    if (energy * 100 <= max_energy * LOW_ENERGY_PERCENT) {
        return LOW_ENERGY_SPEED;
    }
    return 1.0;
}

void Vitals::take_damage(uint16_t amount) {
    if (life <= amount) {
        life = 0;
        return;
    }
    life -= amount;
}

double Vitals::attack_multiplier() const {
    if (life * 100 <= max_life * LOW_LIFE_PERCENT) {
        return LOW_LIFE_ATTACK;
    }
    return 1.0;
}

void Vitals::wake_up(bool slept_in_bed) {
    if (slept_in_bed) {
        life = max_life;
        energy = max_energy;
        return;
    }
    life = max_life / 2;
    energy = max_energy / 2;
}

void Vitals::set_life(uint16_t value) {
    if (value >= max_life) {
        life = max_life;
        return;
    } else if (value == 0) {
        life = 0;
        return;
    }
    life = value;
}

void Vitals::set_energy(uint16_t value) {
    if (value >= max_energy) {
        energy = max_energy;
        return;
    } else if (value == 0) {
        energy = 0;
        return;
    }
    energy = value;
}

void Vitals::increase_max_life(uint32_t amount) {
    const auto increased_max = std::min<uint64_t>(static_cast<uint64_t>(max_life) + amount,
                                                  std::numeric_limits<uint16_t>::max());
    const auto added_life = std::min<uint64_t>(static_cast<uint64_t>(life) + amount, increased_max);
    max_life = static_cast<uint16_t>(increased_max);
    life = static_cast<uint16_t>(added_life);
}

void Vitals::increase_max_energy(uint32_t amount) {
    const auto increased_max = std::min<uint64_t>(static_cast<uint64_t>(max_energy) + amount,
                                                  std::numeric_limits<uint16_t>::max());
    const auto added_energy =
            std::min<uint64_t>(static_cast<uint64_t>(energy) + amount, increased_max);
    max_energy = static_cast<uint16_t>(increased_max);
    energy = static_cast<uint16_t>(added_energy);
}

void Vitals::increase_maxima_by_quarter() {
    const auto increase = [](uint16_t value) {
        const auto increased = (static_cast<uint32_t>(value) * 5U + 3U) / 4U;
        return static_cast<uint16_t>(
                std::min<uint32_t>(increased, std::numeric_limits<uint16_t>::max()));
    };
    max_life = increase(max_life);
    max_energy = increase(max_energy);
    life = increase(life);
    energy = increase(energy);
}
