#pragma once

#include <vector>

#include "core/base_system.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"

/**
 * @brief Manages all systems in the game
 *
 */
class WorldSystem : public Singleton<WorldSystem> {
    static float physical_time;
    static float time_scale;
    static Logger logger;
    static std::vector<BaseSystem*> systems;

public:
    /**
     * @brief Initialize the World System
     *
     * @param physical_time The initial physical time in milliseconds
     * @param time_scale The time scale factor
     */
    static void initialize(float physical_time, float time_scale);
    /**
     * @brief Advances all registered systems by dt milliseconds
     *
     * @param dt Elapsed milliseconds since last step
     */
    static void step(float dt);
    /**
     * @brief Register a system to be updated by the WorldSystem.
     * The higher the priority the earlier it is updated
     *
     * @param system
     */
    static void register_system(BaseSystem* system);
    static float get_physical_time();
    static float get_time_scale();
};
