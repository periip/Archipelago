#include "mimic_ai.hpp"

void MimicAI::update(AIContext& ctx) {
    Creature& creature = ctx.creature;

    // If the mimic hasn't been triggered yet, check if the player is within the trigger radius. If not, stay idle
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

    // If the mimic has been triggered, check if the player is within the attack radius. If so, attack. If not, do
    // nothing
    if (ctx.dist_to_player <= ATTACK_RADIUS) {
        creature.state = CreatureState::ATTACKING;
        ctx.motion.velocity = {0.f, 0.f};
        creature.ani_state = AnimationState::ATTACK;
    }
}
