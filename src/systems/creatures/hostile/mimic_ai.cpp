#include "mimic_ai.hpp"

void MimicAI::update(AIContext& ctx) {
    Creature& creature = ctx.creature;

    if (!creature.is_triggered) {
        if (ctx.dist_to_player < TRIGGER_RADIUS) {
            creature.is_triggered = true;
        } else {
            creature.state = CreatureState::IDLE;
            ctx.motion.velocity = {0.f, 0.f};
            creature.ani_state = AnimationState::IDLE;
        }
        return;
    }

    if (ctx.dist_to_player <= ATTACK_RADIUS) {
        creature.state = CreatureState::ATTACKING;
        ctx.motion.velocity = {0.f, 0.f};
        creature.ani_state = AnimationState::ATTACK;
    } else {
        begin_chase(ctx);
        apply_movement(ctx);
    }
}
