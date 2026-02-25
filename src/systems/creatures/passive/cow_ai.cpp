#include "passive_ai.hpp"
#include "passive_helpers.hpp"

void cow_ai_update(AIContext& ctx) {
    Creature& creature = ctx.creature;
    const Transform& transform = ctx.transform;
    Motion& motion = ctx.motion;

    tick_wander(creature, transform, ctx.elapsed_ms, WANDER_COOLDOWN * 3.f, 300.f);

    apply_movement(creature, transform, motion);
}
