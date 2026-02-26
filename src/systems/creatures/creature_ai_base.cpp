#include "creature_ai_base.hpp"

#include "core/randomizer.hpp"
#include "creature_constants.hpp"

void CreatureAI::apply_movement(AIContext& ctx, float cool_down) {
    Creature& creature = ctx.creature;
    const Transform& transform = ctx.transform;
    Motion& motion = ctx.motion;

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

void CreatureAI::tick_wander(AIContext& ctx, float cooldown_ms, float wander_radius) {
    Creature& creature = ctx.creature;
    const Transform& transform = ctx.transform;

    creature.wander_cooldown -= ctx.elapsed_ms;
    if (creature.wander_cooldown > 0.f) {
        return;
    }

    creature.wander_cooldown = cooldown_ms;
    creature.state = CreatureState::WANDERING;

    const float angle = Randomizer::get_random_float(0.f, 2.f * static_cast<float>(M_PI));
    const float radius = static_cast<float>(rand()) / RAND_MAX * wander_radius;
    creature.target_position = transform.position + vec2{std::cos(angle), std::sin(angle)} * radius;
}

void CreatureAI::begin_flee(AIContext& ctx, float flee_distance) {
    Creature& creature = ctx.creature;
    const Transform& transform = ctx.transform;

    creature.state = CreatureState::FLEEING;
    const vec2 away = glm::normalize(transform.position - ctx.player_pos);
    creature.target_position = transform.position + away * flee_distance;
}

void CreatureAI::begin_chase(AIContext& ctx) {
    ctx.creature.state = CreatureState::CHASING;
    ctx.creature.target_position = ctx.player_pos;
}
