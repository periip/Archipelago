#include "passive_ai.hpp"

void CowAI::update(AIContext& ctx) {
    tick_wander(ctx, WANDER_COOLDOWN * 3.f, 300.f);
    apply_movement(ctx, WANDER_COOLDOWN * 3.f);
}
