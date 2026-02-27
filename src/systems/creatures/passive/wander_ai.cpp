#include "wander_ai.hpp"

WanderAI::WanderAI(float wander_cooldown_ms, float wander_radius)
    : CreatureAI(wander_cooldown_ms, wander_radius) {}

void WanderAI::update(AIContext& ctx) {
    tick_wander(ctx);
    apply_movement(ctx);
}