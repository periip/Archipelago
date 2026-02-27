#include "hostile_ai.hpp"

void HostileAI::chase_and_attack(AIContext& ctx, float attack_radius) {
    Creature& creature = ctx.creature;

    if (ctx.dist_to_player <= attack_radius) {
        creature.state = CreatureState::ATTACKING;
        ctx.motion.velocity = {0.f, 0.f};
        creature.ani_state = AnimationState::ATTACK;
    } else if (ctx.dist_to_player <= creature.detection_radius) {
        begin_chase(ctx);
        apply_movement(ctx);
    } else {
        // Out of range  idle wander
        tick_wander(ctx, WANDER_COOLDOWN * 2.f, 80.f);
        apply_movement(ctx, WANDER_COOLDOWN * 2.f);
    }
}

void SlimeAI::update(AIContext& ctx) {
    // Slimes are slow but always aggressive  smaller detection radius
    chase_and_attack(ctx, 30.f);
}

void SkeletonAI::update(AIContext& ctx) {
    // Skeletons are smarter  larger detection, faster chase
    chase_and_attack(ctx, 40.f);
}