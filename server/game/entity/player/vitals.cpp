#include "vitals.h"


namespace {
constexpr int LOW_ENERGY_PERCENT = 10;
constexpr double LOW_ENERGY_SPEED = 0.5;
}  // namespace

namespace {
constexpr int LOW_LIFE_PERCENT = 20;
constexpr double LOW_LIFE_ATTACK = 0.5;
}  // namespace


Vitals::Vitals(int life, int energy):
        life(life), energy(energy), max_life(life), max_energy(energy) {}

int Vitals::get_life() const { return life; }

int Vitals::get_energy() const { return energy; }

void Vitals::spend_energy(int amount) {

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

void Vitals::take_damage(int amount) {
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

void Vitals::set_life(int value) {
    if (value >= max_life) {
        life = max_life;
        return;
    } else if (value <= 0) {
        life = 0;
        return;
    }
    life = value;
}

void Vitals::set_energy(int value) {
    if (value >= max_energy) {
        energy = max_energy;
        return;
    } else if (value <= 0) {
        energy = 0;
        return;
    }
    energy = value;
}
