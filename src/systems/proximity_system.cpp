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
    for (size_t i = 0; i < registry.proximities.components.size(); ++i) {
        Entity entity = registry.proximities.entities[i];
        auto& [threshold] = registry.proximities.components[i];

        assert(registry.transforms.has(entity) && "Entity with proximity has no transform.");
        const Transform& transform = registry.transforms.get(entity);

        const float distance_sq = distance2(g_player.transform().position, transform.position);
        const float threshold_sq = threshold * threshold;
        const bool nearby = distance_sq < threshold_sq;

        // Square the threshold for a fast calculation (no sqrt)
        if (nearby) {
            if (registry.nearbys.has(entity)) {
                continue;
            }
            registry.nearbys.emplace(entity);
            logger.info("Entity %d is nearby the player.", entity.id());
        } else {
            if (!registry.nearbys.has(entity)) {
                continue;
            }
            registry.nearbys.remove(entity);
            logger.info("Entity %d is no longer nearby the player.", entity.id());
        }
    }
}

std::string ProximitySystem::get_system_name() {
    return "ProximitySystem";
}
