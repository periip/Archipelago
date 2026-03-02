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

        const auto& deadly = registry.deadlys.get(entity);

        // Check if this deadly is allowed to damage the other item
        if (registry.items.has(other)) {
            // If the first item is MAX_ITEMS they can attack all items
            if (deadly.allowed_items.at(0) != ItemType::MAX_ITEMS &&
                std::find(deadly.allowed_items.begin(), deadly.allowed_items.end(), registry.items.get(other).type) ==
                    deadly.allowed_items.end()) {
                return;
            }
        }

        // Check if this deadly is allowed to damage the other creature
        if (registry.creatures.has(other)) {
            // If the first item is MAX_CREATURES they can attack all creatures
            if (deadly.allowed_creatures.at(0) != CreatureType::MAX_CREATURES &&
                std::find(deadly.allowed_creatures.begin(), deadly.allowed_creatures.end(),
                          registry.creatures.get(other).type) == deadly.allowed_creatures.end()) {
                return;
            }
        }

        // Check if this deadly is allowed to damage the player
        if (other == g_player.entity() && !deadly.damage_player) {
            return;
        }

        const int damage = deadly.damage;

        auto& [hp] = registry.healths.get(other);

        logger.info("Entity %d has inflicted %d damage on Entity %d who now has hp %d", entity.id(), damage, other.id(),
                    hp - damage);
        hp -= damage;

        // The entity has died, mark it for cleanup
        if (hp <= 0) {
            CleanupSystem::to_remove.insert(other);
            logger.info(format("Entity %d has died.", other.id()));
        }
    });
}

std::string DamageSystem::get_system_name() {
    return "DamageSystem";
}
