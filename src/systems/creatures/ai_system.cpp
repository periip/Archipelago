#include "creatures_system.hpp"

void CreatureSystem::ai_system(float elapsed_ms) {
    const vec2& player_pos = g_player.transform().position;

    for (const Entity& e : registry.creatures.entities) {
        Creature& creature = registry.creatures.get(e);
        const Transform& transform = registry.transforms.get(e);
        Motion& motion = registry.motions.get(e);

        const CreatureDefinition& def = creature_definitions[creature.type];
        AIContext ctx{creature, transform, motion, player_pos, elapsed_ms};
        def.ai_update(ctx);
    }
}