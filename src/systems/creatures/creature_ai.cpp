#include "creature_ai.hpp"

#include "core/randomizer.hpp"

CreatureAI::CreatureAI(const float _wander_cooldown_ms, const float _wander_radius) :
    wander_cooldown_ms(_wander_cooldown_ms),
    wander_radius(_wander_radius) {}

void CreatureAI::apply_movement(const AIContext& ctx) const {
    Creature& creature = ctx.creature;
    const Transform& transform = ctx.transform;
    Motion& motion = ctx.motion;

    const vec2 delta = creature.target_position - transform.position;
    const float dist = distance2(creature.target_position, transform.position);

    if (dist > 2.f) {
        motion.velocity = glm::normalize(delta) * creature.speed;
        creature.anim_state = AnimationState::WALK;
    } else {
        motion.velocity = {0.f, 0.f};
        creature.anim_state = AnimationState::IDLE;
        creature.state = CreatureState::IDLE;
        creature.wander_cooldown = wander_cooldown_ms;
    }
}

void CreatureAI::tick_wander(const AIContext& ctx) const {
    Creature& creature = ctx.creature;
    const Transform& transform = ctx.transform;

    creature.wander_cooldown -= ctx.elapsed_ms;
    if (creature.wander_cooldown > 0.f) {
        return;
    }

    creature.wander_cooldown = wander_cooldown_ms;
    creature.state = CreatureState::WANDERING;

    const float angle = Randomizer::get_random_float(0.f, 2.f * M_PI);
    const float radius = Randomizer::get_random_float(0.f, wander_radius);
    creature.target_position = transform.position + vec2{std::cos(angle), std::sin(angle)} * radius;
}

// TODO(gurman): Make chase a decorator like flee
void CreatureAI::begin_chase(const AIContext& ctx) const {
    ctx.creature.state = CreatureState::CHASING;
    ctx.creature.target_position = ctx.player_pos;
}
