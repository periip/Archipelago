#include "damage_system.hpp"

#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "core/event.hpp"

void DamageSystem::initialize(int a_priority) {
    logger = Logger("DamageSystem", LoggerCategory::System);
    GameSystem::initialize(a_priority);
    logger.info("Successfully initialized DamageSystem");
}

void DamageSystem::step(float /*dt*/) {
    const size_t num_collisions = registry.collisions.size();
    if (num_collisions == 0) {
        return;
    }
    std::vector<Entity> to_remove;
    to_remove.reserve(num_collisions);

    for (size_t i = 0; i < registry.collisions.size(); i++) {
        Entity entity = registry.collisions.entities[i];
        Entity other = registry.collisions.components[i].other;

        // entity inflicts damage onto other
        if (!registry.deadlys.has(entity)) {
            continue;
        }
        if (!registry.healths.has(other)) {
            continue;
        }

        const int damage = registry.deadlys.get(entity).damage;
        auto& [hp] = registry.healths.get(other);

        logger.info("Entity %d has inflicted %d damage on Entity %d who now has hp %d", entity.id(), damage, other.id(),
                    hp - damage);
        hp -= damage;

        if (hp <= 0) {
            to_remove.push_back(other);
        }
    }

    // Handle the death of entities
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

std::string DamageSystem::get_system_name() {
    return "DamageSystem";
}
