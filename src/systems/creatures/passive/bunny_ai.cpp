#include "passive_ai.hpp"

void BunnyAI::update(AIContext& ctx) {
    flee_and_wander(ctx, 120.f, 200.f, WANDER_COOLDOWN, 200.f);
}
