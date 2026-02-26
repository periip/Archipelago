#pragma once

#include "passive_ai.hpp"
#include "systems/creatures/ai_helpers.hpp"

namespace PassiveAI {
void bunny_ai_update(AIContext& ctx) {
    Creature& creature = ctx.creature;
    const Transform& transform = ctx.transform;
    Motion& motion = ctx.motion;

    const float dist_to_player = glm::length2(transform.position - ctx.player_pos);
    if (dist_to_player < 120.f) {
        creature.state = CreatureState::FLEEING;
        creature.target_position = transform.position + ctx.dist_to_player * 200.f;
        apply_movement(creature, transform, motion);
        return;
    }

    tick_wander(creature, transform, ctx.elapsed_ms, WANDER_COOLDOWN, 200.f);

    apply_movement(creature, transform, motion);
}
}