#pragma once

#include "core/ecs/components.hpp"
#include "systems/creatures/ai_helpers.hpp"

namespace PassiveAI {

inline void flee_and_wander(AIContext& ctx, float flee_radius, float flee_distance, float wander_cooldown,
                            float wander_radius) {
    Creature& creature = ctx.creature;
    const Transform& transform = ctx.transform;
    Motion& motion = ctx.motion;

    const float dist_to_player = glm::length2(transform.position - ctx.player_pos);
    if (dist_to_player < flee_radius) {
        creature.state = CreatureState::FLEEING;
        creature.target_position = transform.position + ctx.dist_to_player * flee_distance;
        apply_movement(creature, transform, motion);
        return;
    }

    tick_wander(creature, transform, ctx.elapsed_ms, wander_cooldown, wander_radius);
    apply_movement(creature, transform, motion);
}

void bunny_ai_update(AIContext& ctx);
void cow_ai_update(AIContext& ctx);
void chicken_ai_update(AIContext& ctx);
}  // namespace PassiveAI
