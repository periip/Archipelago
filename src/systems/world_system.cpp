#include "systems/world_system.hpp"

#include "core/common.hpp"

Logger WorldSystem::logger("WorldSystem", LoggerCategory::System);
std::vector<BaseSystem*> WorldSystem::systems = {};

void WorldSystem::initialize(float a_physical_time, float a_scale) {
    Game::get_instance()->physical_time = a_physical_time;
    Game::get_instance()->time_scale = a_scale;

    logger.info("Successfully initialized WorldSystem");
}

void WorldSystem::step(float dt) {
    // Update the clock system with the time delta dt
    Game::get_instance()->physical_time += dt * Game::get_instance()->time_scale;
    for (auto system : systems) {
        if ((!system->get_pauses() || Game::get_instance()->state == Game::State::PLAYING ||
             Game::get_instance()->state == Game::State::CUTSCENE) &&
            system->is_enabled()) {
            system->step(dt);
        }
    }
}

void WorldSystem::register_system(BaseSystem* system) {
    if (std::find(systems.begin(), systems.end(), system) != systems.end()) {
        logger.warn("System " + system->get_system_name() + " is already registered in WorldSystem");
        return;
    }

    // Use O(n) insertion to keep the systems sorted by priority (intentional
    // due to limited amount of systems)
    auto insert_position = std::upper_bound(
        systems.begin(), systems.end(), system,
        [](const BaseSystem* a, const BaseSystem* b) { return a->get_priority() > b->get_priority(); });
    systems.insert(insert_position, system);
}

float WorldSystem::get_physical_time() {
    return Game::get_instance()->physical_time;
}

float WorldSystem::get_time_scale() {
    return Game::get_instance()->time_scale;
}
