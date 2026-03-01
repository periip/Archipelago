#include "chase_attack_detector.hpp"

#include "core/ecs/registry.hpp"
#include "systems/creatures/creature_ai.hpp"

ChaseAttackDecorator::ChaseAttackDecorator(std::unique_ptr<CreatureAI> inner_ai, float detection_radius,
                                           float attack_radius) :
    inner_ai(std::move(inner_ai)),
    detection_radius(detection_radius),
    attack_radius(attack_radius) {}

void ChaseAttackDecorator::update(AIContext& ctx) {
    if (registry.healths.has(ctx.entity)) {
        Health& health = registry.healths.get(ctx.entity);
        if (health.hp <= HEALTH_TO_FLEE_THRESHOLD) {
            vec2 away = ctx.transform.position - ctx.player_pos;
            away = safe_normalize(away);

            ctx.creature.target_position = ctx.transform.position + away * FLEE_DISTANCE;
            apply_movement(ctx);
            return;
        }
    }

    // Haven't spotted player yet
    if (!ctx.creature.is_aggro && ctx.dist_to_player > detection_radius) {
        inner_ai->update(ctx);
        return;
    }

    ctx.creature.is_aggro = true;
    // If the player is within attack radius, attack. If not, chase the player
    if (ctx.dist_to_player <= attack_radius) {
        set_attacking(ctx);
    } else {
        begin_chase(ctx);
        apply_movement(ctx);
    }
}
