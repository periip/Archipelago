#include "systems/world_system.hpp"

#include <algorithm>
#include <string>

#include "core/logger.hpp"
#include "systems/creatures/creatures_system.hpp"
#include "systems/world_time/world_time_system.hpp"

float WorldSystem::physical_time = 0.0f;
float WorldSystem::time_scale = 1.0f;

Logger WorldSystem::logger("WorldSystem", LoggerCategory::System);
std::vector<BaseSystem*> WorldSystem::systems = {};
static Creature_Systems creatures;
static WorldTimeSystem world_time_system;

void WorldSystem::initialize(float a_physical_time, float a_scale) {
    // Initialize the physical time and time scale
    physical_time = a_physical_time;
    time_scale = a_scale;

    logger.info("Successfully initialized WorldSystem");
}

void WorldSystem::step(float dt) {
    // Update the clock system with the time delta dt
    physical_time += dt * time_scale;
    for (auto system : systems) {
        if (system->is_enabled()) {
            system->step(dt);
        }
    }

    world_time_system.step(dt);

    creatures.spawn_creatures(dt);
    creatures.creatures_ai_system();
    creatures.creatures_movement_system(dt);
    creatures.creatures_attack_system(dt);
}

void WorldSystem::register_system(BaseSystem* system) {
    if (std::find(systems.begin(), systems.end(), system) != systems.end()) {
        logger.warn("System " + system->get_system_name() +
                    " is already registered in WorldSystem");
        return;
    }

    // Use O(n) insertion to keep the systems sorted by priority (intentional
    // due to limited amount of systems)
    auto insert_position =
        std::upper_bound(systems.begin(), systems.end(), system,
                         [](const BaseSystem* a, const BaseSystem* b) {
                             return a->get_priority() > b->get_priority();
                         });
    systems.insert(insert_position, system);
}

float WorldSystem::get_physical_time() {
    return physical_time;
}

float WorldSystem::get_time_scale() {
    return time_scale;
}
