#include "proximity_system.hpp"

#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "core/common.hpp"
#include "core/event.hpp"

void ProximitySystem::initialize(int a_priority) {
    logger = Logger("ProximitySystem", LoggerCategory::System);
    GameSystem::initialize(a_priority);
    on_key_pressed.listen(this, &ProximitySystem::on_key);
    logger.info("ProximitySystem listening to on_key_pressed");
    logger.info("Successfully initialized Proximity System");
}

void ProximitySystem::step(float dt) {
    for (int i = 0; i < registry.interactables.components.size(); ++i) {
        Entity entity = registry.interactables.entities[i];
        auto& [nearby] = registry.interactables.components[i];

        assert(registry.motions.has(entity) &&
               "Intractable entity has no motion.");
        const Motion& motion = registry.motions.get(entity);

        const float distance =
            Math::edist2(g_player.motion().position, motion.position);

        // Square PROMIXTY_THRESHOLD since we are using edist2
        if (distance < PROXIMITY_THRESHOLD * PROXIMITY_THRESHOLD) {
            if (!nearby) {
                logger.info(
                    format("Entity %d is nearby the player.", entity.id()));
            }
            nearby = true;
        } else {
            if (nearby) {
                logger.info(format("Entity %d is no longer nearby the player.",
                                   entity.id()));
            }
            nearby = false;
        }
    }
}

void ProximitySystem::on_key(const int key, int, const int action, int) {
    if (key != GLFW_KEY_E) {
        return;
    }

    if (action != GLFW_PRESS) {
        return;
    }

    for (int i = 0; i < registry.interactables.components.size(); ++i) {
        auto& [nearby] = registry.interactables.components[i];
        if (!nearby) {
            continue;
        }

        Entity entity = registry.interactables.entities[i];

        if (registry.items.has(entity)) {
            auto& [type] = registry.items.get(entity);
            const ItemDefinition& item = items[type];
            auto& items = g_player.inventory().items;

            bool picked_up = false;
            if (items.find(type) != items.end()) {
                // The player already has a stack of this item
                if (items[type] < item.max_stack) {
                    items[type] += 1;
                    picked_up = true;
                }
            } else {
                if (g_player.inventory().used_stacks < item.max_stack) {
                    // Add this item to the players inventory
                    items[type] = 1;
                    g_player.inventory().used_stacks += 1;
                    picked_up = true;
                }
            }

            if (picked_up) {
                logger.info(format("Player picked up item: %s",
                                   item_type_to_str(type)));
                // Remove the picked up entity TODO: Why doesn't this remove????
                registry.remove_all_components_of(entity);
                // Only allow picking up one entity at a time (to support more
                // later we will need a remove list)
                break;
            }
        }
    }
}

std::string ProximitySystem::get_system_name() {
    return "ProximitySystem";
}
