#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "systems/creatures/creatures_system.hpp"
#include "systems/player_control_system.hpp"

void CreatureSystem::attack_player_system(float elapsed_ms) {
    Entity player_entity = g_player.entity();

    registry.collisions.for_each([&](const Entity& e, const Collision& collision) {
        // Only care about collisions involving the player
        const bool player_is_a = (e == player_entity);
        const bool player_is_b = (collision.other == player_entity);
        if (!player_is_a && !player_is_b) {
            return;
        }

        // The creature is whichever side of the collision isn't the player
        const Entity creature = player_is_a ? collision.other : e;

        if (!registry.creatures.has(creature)) {
            return;
        }

        if (!registry.deadlys.has(creature)) {
            return;
        }

        if (!registry.healths.has(player_entity)) {
            return;
        }

        Creature& c = registry.creatures.get(creature);
        c.attack_cooldown -= elapsed_ms;

        if (c.attack_cooldown > 0.f) {
            return;
        }

        const Deadly& deadly = registry.deadlys.get(creature);
        Health& player_health = registry.healths.get(player_entity);
        player_health.hp = std::max(0, player_health.hp - deadly.damage);
        c.attack_cooldown = ATTACK_COOLDOWN;

        logger.info("Player hit by entity %d for %d damage, hp now %d", creature.id(), deadly.damage, player_health.hp);
    });
}
