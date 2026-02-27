#include "neutral_ai.hpp"

#include "core/ecs/creature_definitions.hpp"

void NeutralAI::on_hit(AIContext& ctx) {
    is_aggro = true;
}

void NeutralAI::wander_neutral(AIContext& ctx, const CreatureAIParams& p) {
    tick_wander(ctx, p.wander_cooldown, p.wander_radius);
    apply_movement(ctx, p.wander_cooldown);
}

void NeutralAI::chase_and_attack(AIContext& ctx, const CreatureAIParams& p) {
    if (ctx.dist_to_player <= p.attack_radius) {
        ctx.creature.state = CreatureState::ATTACKING;
        ctx.motion.velocity = {0.f, 0.f};
        ctx.creature.ani_state = AnimationState::ATTACK;
    } else {
        begin_chase(ctx);
        apply_movement(ctx, p.wander_cooldown);
    }
}
