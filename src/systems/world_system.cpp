#include "systems/world_system.hpp"

#include "core/logger.hpp"

#include <algorithm>
#include <string>

float WorldSystem::physical_time = 0.0f;
float WorldSystem::time_scale = 1.0f;
Logger WorldSystem::logger("WorldSystem");
std::vector<BaseSystem*> WorldSystem::systems = {};

void WorldSystem::initialize(float a_physical_time, float a_scale) {
    // Initialize the physical time and time scale
    physical_time = a_physical_time;
    time_scale = a_scale;
    // Priority is omitted for WorldSystem since it will always be called
}

void WorldSystem::step(float dt) {
    // Update the clock system with the time delta dt
    physical_time += dt * time_scale;
    for (auto system : systems) {
        logger.trace("Stepping system " + system->get_system_name() +
                     " with priority " +
                     std::to_string(system->get_priority()));
        system->step(dt);
    }
}

void WorldSystem::register_system(BaseSystem* system) {
    // Register a system to be updated by the WorldSystem
    // Higher the priority the earlier it is updated
    // Use O(n) insertion to keep the systems sorted by priority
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