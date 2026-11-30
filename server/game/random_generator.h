#ifndef __RANDOM_GENERATOR_H__
#define __RANDOM_GENERATOR_H__

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <random>

class RandomGenerator {
    std::mt19937 rng;

public:
    RandomGenerator();
    explicit RandomGenerator(uint32_t seed);

    int get_random_int(int min, int max);
    double get_random_real(double min, double max);
    bool get_random_bool(double probability);

    template <typename Container>
    void shuffle(Container& values) {
        std::shuffle(std::begin(values), std::end(values), rng);
    }
};

#endif  // __RANDOM_GENERATOR_H__
