#include "health_system.hpp"

#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "core/common.hpp"
#include "core/event.hpp"

void HealthSystem::initialize(int a_priority) {
    logger = Logger("HealthSystem", LoggerCategory::System);
    GameSystem::initialize(a_priority);
    logger.info("Successfully initialized Health System");
}

void HealthSystem::step(float /*dt*/) {
    const size_t health_size = registry.healths.components.size();
    std::vector<Entity> to_remove;
    to_remove.reserve(health_size);

    for (size_t i = 0; i < health_size; ++i) {
        const Entity entity = registry.healths.entities[i];
        auto& [hp] = registry.healths.components[i];

        if (hp <= 0) {
            to_remove.push_back(entity);
        }
    }

    for (Entity e : to_remove) {
        // TODO(peyton): Handle death of the player
        if (e == g_player.entity()) {
            continue;
        } else {
            logger.info(format("Entity %d has died.", e.id()));
            registry.remove_all_components_of(e);
        }
    }
}

std::string HealthSystem::get_system_name() {
    return "HealthSystem";
}
