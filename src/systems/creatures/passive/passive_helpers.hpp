#pragma once

#include "core/ecs/ai_context.hpp"
#include "core/map.hpp"
#include "core/randomizer.hpp"
#include "systems/creatures/creatures_system.hpp"

inline void pick_wander_target(Creature& creature, const Transform& transform, float range) {
    for (int attempt = 0; attempt < 5; attempt++) {
        const vec2 candidate = transform.position + vec2(Randomizer::get_random_float(-range, range),
                                                         Randomizer::get_random_float(-range, range));

        if (candidate.x >= 0.f && candidate.x < SAFE_SCREEN_WIDTH && candidate.y >= 0.f &&
            candidate.y < SAFE_SCREEN_HEIGHT && Map::get_instance()->in_bounds(candidate) &&
            Map::get_instance()->is_walkable({1.f, 1.f}, candidate)) {
            creature.target_position = candidate;
            return;
        }
    }
}

// Moves creature toward target_position, sets anim and facing
inline void apply_movement(Creature& creature, const Transform& transform, Motion& motion,
                           AnimationState moving_anim = AnimationState::WALK) {
    const vec2 dir = creature.target_position - transform.position;
    const float dist = glm::length(dir);

    if (dist > 4.f) {
        motion.velocity = (dir / dist) * creature.speed;
        creature.facing_right = dir.x > 0.f;
        creature.ani_state = moving_anim;
    } else {
        motion.velocity = {0.f, 0.f};
        creature.state = CreatureState::IDLE;
        creature.ani_state = AnimationState::IDLE;
    }
}

// Ticks cooldown and picks a new target when it expires, returns true if a new target was picked
inline bool tick_wander(Creature& creature, const Transform& transform, float elapsed_ms, float cooldown_reset,
                        float range) {
    creature.wander_cooldown -= elapsed_ms;
    if (creature.wander_cooldown <= 0.f) {
        creature.state = CreatureState::WANDERING;
        creature.wander_cooldown = cooldown_reset;
        pick_wander_target(creature, transform, range);
        return true;
    }
    return false;
}

inline float remove_small_magnitudes(float num, float min_val) {
    if (num > -min_val && num < min_val) {
        if (num >= 0.0f) {
            return min_val;
        }
        return -min_val;
    }
    return num;
};