#include "passive_ai.hpp"
#include "systems/creatures/ai_helpers.hpp"

namespace PassiveAI {
void cow_ai_update(AIContext& ctx) {
    Creature& creature = ctx.creature;
    const Transform& transform = ctx.transform;
    Motion& motion = ctx.motion;

    constexpr float COW_COOLDOWN = WANDER_COOLDOWN * 3.f;

    tick_wander(creature, transform, ctx.elapsed_ms, COW_COOLDOWN, 300.f);
    apply_movement(creature, transform, motion, COW_COOLDOWN);
}
}  // namespace PassiveAI
