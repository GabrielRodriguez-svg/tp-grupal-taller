#include "random_generator.h"

#include <cstdint>
#include <random>

RandomGenerator::RandomGenerator(): rng(std::random_device{}()) {}

RandomGenerator::RandomGenerator(uint32_t seed): rng(seed) {}

int RandomGenerator::get_random_int(int min, int max) {
    std::uniform_int_distribution<int> dist(min, max);
    return dist(rng);
}

double RandomGenerator::get_random_real(double min, double max) {
    std::uniform_real_distribution<double> dist(min, max);
    return dist(rng);
}

bool RandomGenerator::get_random_bool(double probability) {
    std::bernoulli_distribution dist(probability);
    return dist(rng);
}
