#include "damage_system.hpp"

#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "cleanup_system.hpp"
#include "core/event.hpp"

void DamageSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void DamageSystem::step(float /*dt*/) {
    const size_t num_collisions = registry.collisions.size();
    if (num_collisions == 0) {
        return;
    }
    registry.collisions.for_each([&](const Entity& entity, const Collision& collision) {
        const Entity& other = collision.other;

        // entity inflicts damage onto other
        if (!registry.deadlys.has(entity)) {
            return;
        }
        if (!registry.healths.has(other)) {
            return;
        }

        const int damage = registry.deadlys.get(entity).damage;
        auto& [hp] = registry.healths.get(other);

        logger.info("Entity %d has inflicted %d damage on Entity %d who now has hp %d", entity.id(), damage, other.id(),
                    hp - damage);
        hp -= damage;

        if (hp <= 0) {
            CleanupSystem::to_remove.insert(other);
            logger.info(format("Entity %d has died.", other.id()));
        }
    });
}

std::string DamageSystem::get_system_name() {
    return "DamageSystem";
}
