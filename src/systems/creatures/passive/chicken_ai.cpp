#include "passive_ai.hpp"
#include "passive_helpers.hpp"

static AnimationState chicken_idle_anim(const Creature& creature) {
    return creature.facing_right ? AnimationState::EATING_RIGHT : AnimationState::EATING_LEFT;
}

static AnimationState chicken_run_anim(const Creature&) {
    return AnimationState::RUN_RIGHT;
}

static void chicken_apply_movement(Creature& creature, const Transform& transform, Motion& motion) {
    const vec2 dir = creature.target_position - transform.position;
    const float dist = glm::length(dir);

    if (dist > 4.f) {
        motion.velocity = (dir / dist) * creature.speed;
        creature.facing_right = dir.x > 0.f;
        creature.ani_state = chicken_run_anim(creature);
    } else {
        motion.velocity = {0.f, 0.f};
        creature.state = CreatureState::IDLE;
        creature.ani_state = chicken_idle_anim(creature);
    }
}

void chicken_ai_update(AIContext& ctx) {
    Creature& creature = ctx.creature;
    const Transform& transform = ctx.transform;
    Motion& motion = ctx.motion;

    const float dist_to_player = glm::length(transform.position - ctx.player_pos);
    if (dist_to_player < 80.f) {
        creature.state = CreatureState::FLEEING;
        const vec2 away = glm::normalize(transform.position - ctx.player_pos);
        creature.target_position = transform.position + away * 150.f;
        chicken_apply_movement(creature, transform, motion);
        return;
    }

    tick_wander(creature, transform, ctx.elapsed_ms, WANDER_COOLDOWN * 0.4f, 100.f);

    chicken_apply_movement(creature, transform, motion);
}
