#include "proximity_system.hpp"

#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "core/common.hpp"
#include "core/event.hpp"

void ProximitySystem::initialize(int a_priority) {
    logger = Logger("ProximitySystem", LoggerCategory::System);
    GameSystem::initialize(a_priority);
    logger.info("ProximitySystem listening to on_key_pressed");
    logger.info("Successfully initialized Proximity System");
}

void ProximitySystem::step(float /*dt*/) {
    for (size_t i = 0; i < registry.interactables.components.size(); ++i) {
        Entity entity = registry.interactables.entities[i];
        auto& [nearby, _] = registry.interactables.components[i];

        assert(registry.transforms.has(entity) && "Intractable entity has no transform.");
        const Transform& transform = registry.transforms.get(entity);

        const float distance = Math::edist2(g_player.transform().position, transform.position);

        // Square PROXIMITY_THRESHOLD since we are using edist2
        if (distance < PROXIMITY_THRESHOLD * PROXIMITY_THRESHOLD) {
            if (!nearby) {
                logger.info("Entity %d is nearby the player.", entity.id());
            }
            nearby = true;
        } else {
            if (nearby) {
                logger.info("Entity %d is no longer nearby the player.", entity.id());
            }
            nearby = false;
        }
    }
}

std::string ProximitySystem::get_system_name() {
    return "ProximitySystem";
}
