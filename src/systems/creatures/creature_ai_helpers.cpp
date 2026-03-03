#include "systems/creatures/creature_ai_helpers.hpp"

#include <glm/gtx/norm.hpp>

#include "core/map.hpp"
#include "core/randomizer.hpp"
#include "systems/creatures/creature_constants.hpp"

namespace AIHelpers {

// move the creature untill it gets to its desintation, set it to idle if it gets there
// check if it gets stuck
void apply_movement(const AIContext& ctx, float wander_cooldown_ms) {
    const float dist_sq = distance2(ctx.creature.target_position, ctx.transform.position);

    if (dist_sq > CLOSENESS_THRESHOLD) {
        const vec2 dir = ctx.creature.target_position - ctx.transform.position;
        if (glm::length2(dir) < MIN_DIR_LEN_SQ) {
            ctx.motion.velocity = {0.f, 0.f};
            ctx.creature.wander_cooldown = wander_cooldown_ms;
            return;
        }
        ctx.motion.velocity = glm::normalize(dir) * ctx.creature.speed;
        ctx.creature.ani_state = AnimationState::WALK;

    } else {
        ctx.motion.velocity = {0.f, 0.f};
        ctx.creature.wander_cooldown = wander_cooldown_ms;
    }
}

// If wander cooldown is up, pick a new random target position within wander radius
void tick_wander(const AIContext& ctx, float wander_cooldown_ms, float wander_radius) {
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
    const vec2 candidate = ctx.transform.position + vec2(cos(angle), sin(angle)) * radius;
    ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(candidate);
}

// Set the creature to Chasing state, update animation, and set target position towards player
void begin_chase(const AIContext& ctx) {
    set_chasing(ctx);
    ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(ctx.player_pos);
}

// If the creature has been stuck for longer than the time limit, pick a new random target position within wander radius
// and set it to idle to reset movement
void check_stuckness(const AIContext& ctx, float wander_radius) {
    ctx.creature.stuck_timer -= ctx.elapsed_ms;
    if (ctx.creature.stuck_timer > 0.f) {
        return;
    }

    ctx.creature.stuck_timer = STUCK_TIME_LIMIT;
    const float dist_moved_sq = distance2(ctx.transform.position, ctx.creature.last_position);
    if (dist_moved_sq < STUCK_THRESHOLD) {
        const float angle = Randomizer::get_random_float(0.f, 2.f * M_PI);
        const vec2 candidate = ctx.transform.position + vec2(cos(angle), sin(angle)) * wander_radius;
        ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(candidate);
        set_idle(ctx, WANDER_COOLDOWN);
    }
    ctx.creature.last_position = ctx.transform.position;
}

// If the creature is close enough to its target position, set it to idle and reset the wander cooldown; otherwise, set
void set_idle(const AIContext& ctx, float wander_cooldown_ms) {
    ctx.creature.state = CreatureState::IDLE;
    ctx.creature.ani_state = AnimationState::IDLE;
    ctx.motion.velocity = {0.f, 0.f};
    ctx.creature.wander_cooldown = wander_cooldown_ms;
}

// Set the creature to walking state and update animation
void set_walking(const AIContext& ctx) {
    ctx.creature.state = CreatureState::WANDERING;
    ctx.creature.ani_state = AnimationState::WALK;
}

// Set the creature to Chasing state, update animation
void set_chasing(const AIContext& ctx) {
    ctx.creature.state = CreatureState::CHASING;
    ctx.creature.ani_state = AnimationState::WALK;
}

// Set the creature to Attacking state, update animation, and set velocity to 0
void set_attacking(const AIContext& ctx) {
    ctx.creature.state = CreatureState::ATTACKING;
    ctx.creature.ani_state = AnimationState::ATTACK;
    ctx.motion.velocity = {0.f, 0.f};
}

// Set the creature to Fleeing state, update animation, and set target position opposite of player
void set_fleeing(const AIContext& ctx, const vec2 direction) {
    ctx.creature.state = CreatureState::FLEEING;
    ctx.creature.ani_state = AnimationState::WALK;
    ctx.creature.target_position = ctx.transform.position + direction;
}

// If the vector is very small, return a default direction to avoid instability in movement logic
vec2 safe_normalize(vec2 v) {
    if (glm::length2(v) < MIN_DIR_LEN_SQ) {
        return {1.0f, 0.0f};
    }
    return glm::normalize(v);
}

}  // namespace AIHelpers
