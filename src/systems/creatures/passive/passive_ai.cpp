#include "passive_ai.hpp"

#include "systems/creatures/creature_constants.hpp"

void PassiveAI::flee_and_wander(AIContext& ctx, float flee_radius, float flee_distance, float wander_cooldown,
                                float wander_radius) {
    const float dist_to_player = glm::length2(ctx.transform.position - ctx.player_pos);
    if (dist_to_player < flee_radius) {
        begin_flee(ctx, flee_distance);
        apply_movement(ctx);
        return;
    }

    tick_wander(ctx, wander_cooldown, wander_radius);
    apply_movement(ctx);
}
