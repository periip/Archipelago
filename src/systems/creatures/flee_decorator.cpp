#include "flee_decorator.hpp"

#include <utility>

FleeDecorator::FleeDecorator(std::unique_ptr<CreatureAI> _inner_ai, const float _flee_distance,
                             const float _flee_radius) :
    inner_ai(std::move(_inner_ai)),
    flee_distance(_flee_distance),
    flee_radius(_flee_radius) {}

void FleeDecorator::update(AIContext& ctx) {
    if (ctx.dist_to_player < flee_radius) {
        Creature& creature = ctx.creature;
        const Transform& transform = ctx.transform;

        creature.state = CreatureState::FLEEING;
        creature.ani_state = AnimationState::WALK;

        vec2 away = transform.position - ctx.player_pos;
        away = safe_normalize(away);

        creature.target_position = transform.position + away * flee_distance;
        apply_movement(ctx);
        return;
    }

    if (inner_ai != nullptr) {
        inner_ai->update(ctx);
    }
}

// Returns a normalized vector in the same direction as v. If v is the zero vector, returns (1, 0) instead
vec2 FleeDecorator::safe_normalize(vec2 v) {
    if (length2(v) < MIN_DIR_LEN_SQ) {
        return vec2(1.0f, 0.0f);
    }
    return glm::normalize(v);
}
