#include "proximity_system.hpp"

#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "core/common.hpp"
#include "core/event.hpp"

void ProximitySystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void ProximitySystem::step(float /*dt*/) {
    registry.proximities.for_each([&](const Entity& entity, Proximity& proximity) {
        const float threshold = proximity.threshold_distance;

        assert(registry.transforms.has(entity) && "Entity with proximity has no transform.");
        const Transform& transform = registry.transforms.get(entity);

        const float distance_sq = distance2(g_player.transform().position, transform.position);
        const float threshold_sq = threshold * threshold;
        const bool nearby = distance_sq < threshold_sq;

        // Square the threshold for a fast calculation (no sqrt)
        if (nearby) {
            if (registry.nearbys.has(entity)) {
                return;
            }
            registry.nearbys.emplace(entity);
            logger.info("Entity %d is nearby the player.", entity.id());
        } else {
            if (!registry.nearbys.has(entity)) {
                return;
            }
            registry.nearbys.remove(entity);
            logger.info("Entity %d is no longer nearby the player.", entity.id());
        }
    });
}

std::string ProximitySystem::get_system_name() {
    return "ProximitySystem";
}
