#pragma once

#include <algorithm>
#include <random>

#include "core/singleton.hpp"

/**
 * @brief Global randomizer. All random game events should be passed through
 * here. Maybe include noise functions in here later.
 *
 */
class Randomizer : public Singleton<Randomizer> {
    friend class Singleton<Randomizer>;

    static std::default_random_engine rng;

public:
    /**
     * @brief Get the internal random number generator
     *
     * @return std::default_random_engine&
     */
    static std::default_random_engine& get_internal_rng();

    /**
     * @brief Get a random integer within the specified inclusive range
     *
     * @param min_inclusive The minimmum value (inclusive)
     * @param max_inclusive The maximum value (inclusive)
     * @return int
     */
    static int get_random_int(int min_inclusive, int max_inclusive);

    /**
     * @brief Get a random float within the specified inclusive range
     *
     * @param min_inclusive The minimum value (inclusive)
     * @param max_inclusive The maximum value (inclusive)
     * @return float
     */
    static float get_random_float(float min_inclusive, float max_inclusive);

    template <class T>
    static void shuffle(std::vector<T>& vec) {
        std::shuffle(vec.begin(), vec.end(), rng);
    }
};
