#include "chase_attack_detector.hpp"

ChaseAttackDecorator::ChaseAttackDecorator(std::unique_ptr<CreatureAI> inner_ai, float detection_radius,
                                           float attack_radius) :
    inner_ai(std::move(inner_ai)),
    detection_radius(detection_radius),
    attack_radius(attack_radius) {}

void ChaseAttackDecorator::update(AIContext& ctx) {
    // Haven't spotted player yet
    if (!ctx.creature.is_aggro && ctx.dist_to_player > detection_radius) {
        inner_ai->update(ctx);
        return;
    }

    ctx.creature.is_aggro = true;
    // If the player is within attack radius, attack. If not, chase the player
    if (ctx.dist_to_player <= attack_radius) {
        ctx.creature.state = CreatureState::ATTACKING;
        ctx.creature.ani_state = AnimationState::ATTACK;
        ctx.motion.velocity = {0.f, 0.f};
    } else {
        begin_chase(ctx);
        apply_movement(ctx);
    }
}
