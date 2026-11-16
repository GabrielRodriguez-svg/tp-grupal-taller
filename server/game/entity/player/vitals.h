#ifndef __VITALS_H__
#define __VITALS_H__


class Vitals {
private:

    int life;
    int energy;
    int max_life;
    int max_energy;

public:
    Vitals(int life, int energy);

    int get_life() const;
    int get_energy() const;

    void spend_energy(int amount);
    bool is_unconscious() const;
    void take_damage(int amount);
    void wake_up(bool slept_in_bed);

    double speed_multiplier() const;
    double attack_multiplier() const;

    void set_life(int value);
    void set_energy(int value);

};

#endif  // __VITALS_H__
