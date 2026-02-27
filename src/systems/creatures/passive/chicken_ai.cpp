#include "core/ecs/creature_definitions.hpp"
#include "passive_ai.hpp"

void ChickenAI::update(AIContext& ctx) {
    const auto& p = creature_definitions[ctx.creature.type].ai_params;
    flee_and_wander(ctx, p);
}
