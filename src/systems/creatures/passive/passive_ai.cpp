#include "passive_ai.hpp"

#include "core/ecs/creature_definitions.hpp"

void PassiveAI::flee_and_wander(AIContext& ctx, const CreatureAIParams& p) {
    const float dist_sq = glm::length2(ctx.transform.position - ctx.player_pos);
    const float flee_sq = p.flee_radius * p.flee_radius;

    if (dist_sq < flee_sq) {
        begin_flee(ctx, p.flee_distance);
        apply_movement(ctx, p.wander_cooldown);
        return;
    }

    tick_wander(ctx, p.wander_cooldown, p.wander_radius);
    apply_movement(ctx, p.wander_cooldown);
}
