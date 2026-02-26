#include "passive_ai.hpp"

namespace PassiveAI {
void chicken_ai_update(AIContext& ctx) {
    flee_and_wander(ctx, 120.f, 200.f, WANDER_COOLDOWN * 0.4f, 200.f);
}
}  // namespace PassiveAI
