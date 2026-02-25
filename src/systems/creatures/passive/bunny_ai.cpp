#pragma once

#include "systems/creatures/passive/passive_helpers.hpp"

void bunny_ai_update(AIContext& ctx) {
    Creature&        creature  = ctx.creature;
    const Transform& transform = ctx.transform;
    Motion&          motion    = ctx.motion;

    const float dist_to_player = glm::length(transform.position - ctx.player_pos);
    if (dist_to_player < 120.f) {
        creature.state           = CreatureState::FLEEING;
        const vec2 away          = glm::normalize(transform.position - ctx.player_pos);
        creature.target_position = transform.position + away * 200.f;
        apply_movement(creature, transform, motion);
        return;
    }

    tick_wander(creature, transform, ctx.elapsed_ms, WANDER_COOLDOWN, 200.f);
    
    apply_movement(creature, transform, motion);
}