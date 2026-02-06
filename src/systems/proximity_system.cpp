#include "proximity_system.hpp"

#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "core/common.hpp"

void ProximitySystem::initialize(int a_priority) {
    logger = Logger("ProximitySystem", LoggerCategory::System);
    GameSystem::initialize(a_priority);
    logger.info("Successfully initialized Proximity System");
}

void ProximitySystem::step(float dt) {
    for (int i = 0; i < registry.interactables.components.size(); ++i) {
        const Entity entity = registry.interactables.entities[i];
        auto& [nearby] = registry.interactables.components[i];

        assert(registry.motions.has(entity) &&
               "Intractable entity has no motion.");
        const Motion& motion = registry.motions.get(entity);

        const float distance =
            Math::edist2(g_player.motion().position, motion.position);

        if (distance < PROXIMITY_THRESHOLD) {
            nearby = true;
        } else {
            nearby = false;
        }
    }
}

std::string ProximitySystem::get_system_name() {
    return "ProximitySystem";
}
