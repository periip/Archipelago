#pragma once

#include <random>

#include "core/singleton.hpp"

/**
 * @brief Global randomizer. All random game events should be passed through here.
 * Maybe include noise functions in here later.
 *
 */
class Randomizer : public Singleton<Randomizer>{
    friend class Singleton<Randomizer>;

    static std::default_random_engine rng;
public:
    static std::default_random_engine& get_internal_rng();
    static int get_random_int(int min_inclusive, int max_inclusive);
    static float get_random_float(float min_inclusive, float max_inclusive);
};