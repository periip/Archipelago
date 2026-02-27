#include "core/ecs/creature_definitions.hpp"
#include "hostile_ai.hpp"

void SlimeAI::update(AIContext& ctx) {
    const CreatureAIParams& p = creature_definitions[ctx.creature.type].ai_params;
    chase_and_attack(ctx, p);
}
