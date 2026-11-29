#ifndef __RANDOM_GENERATOR_H__
#define __RANDOM_GENERATOR_H__

#include <random>

class RandomGenerator {
    std::mt19937 rng;

public:
    RandomGenerator();

    int get_random_int(int min, int max);

    std::mt19937& get_engine();
};

#endif  // __RANDOM_GENERATOR_H__
