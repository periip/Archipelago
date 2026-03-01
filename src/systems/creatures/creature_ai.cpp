#include "creature_ai.hpp"

#include "core/map.hpp"
#include "core/randomizer.hpp"

CreatureAI::CreatureAI(const float _wander_cooldown_ms, const float _wander_radius) :
    wander_cooldown_ms(_wander_cooldown_ms),
    wander_radius(_wander_radius) {}

void CreatureAI::apply_movement(const AIContext& ctx) const {
    const float dist = distance2(ctx.creature.target_position, ctx.transform.position);

    if (dist > CLOSENESS_THRESHOLD) {
        const vec2 dir = ctx.creature.target_position - ctx.transform.position;
        if (glm::length2(dir) < MIN_DIR_LEN_SQ) {
            set_idle(ctx);
            return;
        }
        ctx.motion.velocity = glm::normalize(dir) * ctx.creature.speed;
        set_walking(ctx);
    } else {
        set_idle(ctx);
    }

    check_stuckness(ctx);
}

void CreatureAI::tick_wander(const AIContext& ctx) const {
    if (ctx.creature.state != CreatureState::IDLE) {
        return;
    }

    ctx.creature.wander_cooldown -= ctx.elapsed_ms;
    if (ctx.creature.wander_cooldown > 0.f) {
        return;
    }

    ctx.creature.wander_cooldown = wander_cooldown_ms;
    ctx.creature.state = CreatureState::WANDERING;

    const float angle = Randomizer::get_random_float(0.f, 2.f * M_PI);
    const float radius = Randomizer::get_random_float(1.f, wander_radius);
    const vec2 candidate_position = ctx.transform.position + vec2(cos(angle), sin(angle)) * radius;
    ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(candidate_position);
}

void CreatureAI::begin_chase(const AIContext& ctx) const {
    set_chasing(ctx);
    ctx.creature.target_position = ctx.player_pos;
}

void CreatureAI::set_idle(const AIContext& ctx) const {
    ctx.creature.state = CreatureState::IDLE;
    ctx.creature.ani_state = AnimationState::IDLE;
    ctx.motion.velocity = {0.f, 0.f};
    ctx.creature.wander_cooldown = wander_cooldown_ms;
}

void CreatureAI::set_walking(const AIContext& ctx) const {
    ctx.creature.state = CreatureState::WANDERING;
    ctx.creature.ani_state = AnimationState::WALK;
}

void CreatureAI::set_chasing(const AIContext& ctx) const {
    ctx.creature.state = CreatureState::CHASING;
    ctx.creature.ani_state = AnimationState::WALK;
}

void CreatureAI::set_attacking(const AIContext& ctx) const {
    ctx.creature.state = CreatureState::ATTACKING;
    ctx.creature.ani_state = AnimationState::ATTACK;
    ctx.motion.velocity = {0.f, 0.f};
}

void CreatureAI::set_fleeing(const AIContext& ctx, const vec2 direction) const {
    ctx.creature.state = CreatureState::FLEEING;
    ctx.creature.ani_state = AnimationState::WALK;
    ctx.creature.target_position = ctx.transform.position + direction;
}

void CreatureAI::check_stuckness(const AIContext& ctx) const {
    ctx.creature.stuck_timer -= ctx.elapsed_ms;

    if (ctx.creature.stuck_timer > 0.f) {
        return;
    }
    // If the creature has been stuck for too long, reset its target position to a random position and set it to
    // idle
    ctx.creature.stuck_timer = STUCK_TIME_LIMIT;
    const float dist_moved_sq = distance2(ctx.transform.position, ctx.creature.last_position);
    if (dist_moved_sq < STUCK_THRESHOLD) {
        const float angle = Randomizer::get_random_float(0.f, 2.f * M_PI);
        const vec2 candidate_position = ctx.transform.position + vec2(cos(angle), sin(angle)) * wander_radius;
        ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(candidate_position);
        set_idle(ctx);
    }
    ctx.creature.last_position = ctx.transform.position;
}

// Returns a normalized vector in the same direction as v. If v is the zero vector, returns (1, 0) instead
vec2 CreatureAI::safe_normalize(vec2 v) {
    if (length2(v) < MIN_DIR_LEN_SQ) {
        return vec2(1.0f, 0.0f);
    }
    return glm::normalize(v);
}
