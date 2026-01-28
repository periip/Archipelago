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
    static void initialize(float physical_time, float time_scale);
    static void step(float dt);
    static void register_system(BaseSystem* system);
    static float get_physical_time();
    static float get_time_scale();
};
