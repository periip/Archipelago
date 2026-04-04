#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "creatures_system.hpp"
#include "systems/damage_system.hpp"

void CreatureSystem::ai_system(const float elapsed_ms) {
    const vec2& player_pos = g_player.transform().position;

    // Update the AI of all creatures
    registry.creatures.for_each([&](const Entity& e, Creature& creature) {
        if (!registry.transforms.has(e) || !registry.motions.has(e)) {
            logger.info("Creature entity %d missing motion or transforms", e.id());
            return;
        }

        if (creature.state == CreatureState::DEAD) {
            Transform& transform = registry.transforms.get(e);
            Motion& motion = registry.motions.get(e);
            const AIContext ctx{e, creature, transform, motion, player_pos, 0.f, elapsed_ms};
            if (AIHelpers::is_death_animation_done(ctx)) {
                DamageSystem::get_instance()->drop_loot_and_cleanup(e, transform.position);
            }
            return;
        }

        // Update timers
        // "Best code ever"
        creature.timers.wander_cooldown = std::max(-60.f, creature.timers.wander_cooldown - elapsed_ms);
        creature.timers.attack_cooldown = std::max(-60.f, creature.timers.attack_cooldown - elapsed_ms);
        creature.timers.attack_timer = std::max(-60.f, creature.timers.attack_timer - elapsed_ms);
        creature.timers.hit_timer = std::max(-60.f, creature.timers.hit_timer - elapsed_ms);
        creature.timers.deaggro_timer = std::max(-60.f, creature.timers.deaggro_timer - elapsed_ms);
        creature.timers.detrigger_timer = std::max(-60.f, creature.timers.detrigger_timer - elapsed_ms);
        creature.timers.stuck_timer = std::max(-60.f, creature.timers.stuck_timer - elapsed_ms);

        Transform& transform = registry.transforms.get(e);
        Motion& motion = registry.motions.get(e);

        const auto def_it = creature_definitions.find(creature.type);
        if (def_it == creature_definitions.end()) {
            logger.error("Missing creature definition for '%s' on entity %d", creature.type.c_str(), e.id());
            return;
        }

        const CreatureDefinition& def = def_it->second;

        if (def.ai_update == nullptr) {
            logger.error("Creature definition '%s' has no AI update handler", creature.type.c_str());
            return;
        }
        // Calculate the distance to the player and create the AI context for the creature
        const float dist_to_player = length(transform.position - player_pos);
        AIContext ctx{e, creature, transform, motion, player_pos, dist_to_player, elapsed_ms};

        def.ai_update->update(ctx);
    });
}
