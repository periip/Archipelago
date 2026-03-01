#pragma once

#include "core/ecs/components.hpp"
#include "systems/creatures/creature_ai_helpers.hpp"
#include "systems/creatures/creature_constants.hpp"

class CreatureAI {
public:
    CreatureAI() = default;
    CreatureAI(float wander_cooldown_ms, float wander_radius);
    virtual ~CreatureAI() = default;
    virtual void update(AIContext& ctx) = 0;

protected:
    float wander_cooldown_ms = WANDER_COOLDOWN;
    float wander_radius = 80.f;

    void apply_movement(const AIContext& ctx) const {
        AIHelpers::apply_movement(ctx, wander_cooldown_ms);
    }

    void tick_wander(const AIContext& ctx) const {
        AIHelpers::tick_wander(ctx, wander_cooldown_ms, wander_radius);
    }

    void begin_chase(const AIContext& ctx) const {
        AIHelpers::begin_chase(ctx);
    }

    void check_stuckness(const AIContext& ctx) const {
        AIHelpers::check_stuckness(ctx, wander_radius);
    }

    void set_idle(const AIContext& ctx) const {
        AIHelpers::set_idle(ctx, wander_cooldown_ms);
    }

    void set_walking(const AIContext& ctx) const {
        AIHelpers::set_walking(ctx);
    }

    void set_chasing(const AIContext& ctx) const {
        AIHelpers::set_chasing(ctx);
    }

    void set_attacking(const AIContext& ctx) const {
        AIHelpers::set_attacking(ctx);
    }

    void set_fleeing(const AIContext& ctx, vec2 d) const {
        AIHelpers::set_fleeing(ctx, d);
    }

    static vec2 safe_normalize(vec2 v) {
        return AIHelpers::safe_normalize(v);
    }
};
