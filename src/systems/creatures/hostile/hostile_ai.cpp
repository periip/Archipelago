#include "hostile_ai.hpp"

#include "core/ecs/creature_definitions.hpp"

void HostileAI::chase_and_attack(AIContext& ctx, const CreatureAIParams& p) {
    Creature& creature = ctx.creature;

    if (ctx.dist_to_player <= p.attack_radius) {
        creature.state = CreatureState::ATTACKING;
        ctx.motion.velocity = {0.f, 0.f};
        creature.ani_state = AnimationState::ATTACK;
    } else if (ctx.dist_to_player <= creature.detection_radius) {
        begin_chase(ctx);
        apply_movement(ctx, p.wander_cooldown);
    } else {
        tick_wander(ctx, p.wander_cooldown, p.wander_radius);
        apply_movement(ctx, p.wander_cooldown);
    }
}
