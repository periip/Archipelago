#pragma once

#include "core/ecs/components.hpp"
#include "systems/creatures/creature_constants.hpp"

class CreatureAI {
public:
    virtual ~CreatureAI() = default;
    virtual void update(AIContext& ctx) = 0;

protected:
    // Shared movement helpers defined in creature_ai_base.cpp
    const float WANDER_DIST = 1000.0f;
    const float MIN_MOVEMENT = 150.0f;
    void apply_movement(AIContext& ctx, float cool_down = WANDER_COOLDOWN);
    void tick_wander(AIContext& ctx, float cooldown_ms = WANDER_COOLDOWN, float wander_radius = 80.f);
    void begin_flee(AIContext& ctx, float flee_distance = 150.f);
    void begin_chase(AIContext& ctx);
};
