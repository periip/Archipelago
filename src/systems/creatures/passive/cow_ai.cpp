#include "core/ecs/creature_definitions.hpp"
#include "passive_ai.hpp"

void CowAI::update(AIContext& ctx) {
    const CreatureAIParams& p = creature_definitions[ctx.creature.type].ai_params;
    tick_wander(ctx, p.wander_cooldown, p.wander_radius);
    apply_movement(ctx, p.wander_cooldown);
}
