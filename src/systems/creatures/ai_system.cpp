#include "creatures_system.hpp"

void CreatureSystem::ai_system(float elapsed_ms) {
    const vec2& player_pos = g_player.transform().position;

    for (const Entity& e : registry.creatures.entities) {
        if (!registry.transforms.has(e) || !registry.motions.has(e)) {
            logger.info("Creature entity %d missing motion or tranforms", e.id());
            continue;
        }

        Creature& creature = registry.creatures.get(e);
        const Transform& transform = registry.transforms.get(e);
        Motion& motion = registry.motions.get(e);

        const CreatureDefinition& def = creature_definitions[creature.type];

        if (def.ai_update == nullptr) {
            continue;  // for creatures without ai yet
        }

        const float dist_to_player = glm::length(transform.position - player_pos);
        AIContext ctx{creature, transform, motion, player_pos, dist_to_player, elapsed_ms};
        def.ai_update(ctx);
    }
}
