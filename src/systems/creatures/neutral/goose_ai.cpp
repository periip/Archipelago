#include "core/ecs/creature_definitions.hpp"
#include "neutral_ai.hpp"

void GooseAI::update(AIContext& ctx) {
    const CreatureAIParams& p = creature_definitions[ctx.creature.type].ai_params;
    if (is_aggro) {
        chase_and_attack(ctx, p);
        return;
    }
    wander_neutral(ctx, p);
}
