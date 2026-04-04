#include "core/randomizer.hpp"

#ifndef NDEBUG
std::default_random_engine Randomizer::rng(0);  // set seed to 0 for now
#else
std::default_random_engine Randomizer::rng(std::random_device{}());
#endif

std::default_random_engine& Randomizer::get_internal_rng() {
    return rng;
}

int Randomizer::get_random_int(int min_inclusive, int max_inclusive) {
    std::uniform_int_distribution<int> dist(min_inclusive, max_inclusive);
    return dist(rng);
}

float Randomizer::get_random_float(float min_inclusive, float max_inclusive) {
    std::uniform_real_distribution<float> dist(min_inclusive, max_inclusive);
    return dist(rng);
}
