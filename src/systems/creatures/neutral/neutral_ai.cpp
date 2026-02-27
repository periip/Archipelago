#include "neutral_ai.hpp"

void NeutralAI::on_hit(AIContext& ctx) {
    is_aggro = true;
}

void NeutralAI::wander_neutral(AIContext& ctx, float cooldown, float radius) {
    tick_wander(ctx, cooldown, radius);
    apply_movement(ctx, cooldown);
}

void NeutralAI::chase_and_attack(AIContext& ctx, float attack_radius) {
    if (ctx.dist_to_player <= attack_radius) {
        ctx.creature.state = CreatureState::ATTACKING;
        ctx.motion.velocity = {0.f, 0.f};
        ctx.creature.ani_state = AnimationState::ATTACK;
    } else {
        begin_chase(ctx);
        apply_movement(ctx);
    }
}

void GooseAI::update(AIContext& ctx) {
    if (is_aggro) {
        chase_and_attack(ctx, 40.f);
        return;
    }
    wander_neutral(ctx, WANDER_COOLDOWN, 100.f);
}

void WolfAI::update(AIContext& ctx) {
    if (is_aggro) {
        chase_and_attack(ctx, 40.f);
        return;
    }
    // Wolves wander more aggressively than geese
    wander_neutral(ctx, WANDER_COOLDOWN * 0.5f, 200.f);
}