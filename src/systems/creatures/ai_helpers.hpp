#pragma once

#include "core/common.hpp"
#include "core/ecs/components.hpp"
#include "core/randomizer.hpp"
#include "systems/creatures/creature_constants.hpp"

inline void apply_movement(Creature& creature, const Transform& transform, Motion& motion,
                           float cool_down = WANDER_COOLDOWN) {
    const vec2 delta = creature.target_position - transform.position;
    const float dist = distance2(creature.target_position, transform.position);

    if (dist > 2.f) {
        motion.velocity = glm::normalize(delta) * creature.speed;
        creature.ani_state = AnimationState::WALK;
    } else {
        motion.velocity = {0.f, 0.f};
        creature.ani_state = AnimationState::IDLE;
        creature.state = CreatureState::IDLE;
        creature.wander_cooldown = cool_down;
    }
}

inline void tick_wander(Creature& creature, const Transform& transform, float elapsed_ms,
                        float cooldown_ms = WANDER_COOLDOWN, float wander_radius = 80.f) {
    creature.wander_cooldown -= elapsed_ms;
    if (creature.wander_cooldown > 0.f) {
        return;
    }

    creature.wander_cooldown = cooldown_ms;
    creature.state = CreatureState::WANDERING;

    const float angle = Randomizer::get_random_float(0.f, 2.f * static_cast<float>(M_PI));
    const float radius = static_cast<float>(rand()) / RAND_MAX * wander_radius;
    creature.target_position = transform.position + vec2{std::cos(angle), std::sin(angle)} * radius;
}

// Sets the creature fleeing directly away from origin by flee_distance.
inline void begin_flee(Creature& creature, const Transform& transform, const vec2& origin,
                       float flee_distance = 150.f) {
    creature.state = CreatureState::FLEEING;
    const vec2 away = glm::normalize(transform.position - origin);
    creature.target_position = transform.position + away * flee_distance;
}

// Points the creature toward a target (e.g. the player).
inline void begin_chase(Creature& creature, const vec2& target_pos) {
    creature.state = CreatureState::CHASING;
    creature.target_position = target_pos;
}
