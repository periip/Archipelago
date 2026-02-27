#include "passive_ai.hpp"

#include "systems/creatures/creature_constants.hpp"

void PassiveAI::update(AIContext& ctx) {
    tick_wander(ctx);
    apply_movement(ctx);
}
