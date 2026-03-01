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
        if (length2(away) < MIN_DIR_LEN_SQ) {
            away = vec2{FLEE_FALLBACK_X, FLEE_FALLBACK_Y};
        } else {
            away = glm::normalize(away);
        }

        creature.target_position = transform.position + away * flee_distance;
        apply_movement(ctx);
        return;
    }

    if (inner_ai != nullptr) {
        inner_ai->update(ctx);
    }
}
