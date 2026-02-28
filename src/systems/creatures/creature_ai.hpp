#pragma once

#include "core/ecs/components.hpp"
#include "systems/creatures/creature_constants.hpp"

class CreatureAI {
    const float WANDER_DIST = 1000.0f;
    const float MIN_MOVEMENT = 150.0f;

    float wander_cooldown_ms = WANDER_COOLDOWN;
    float wander_radius = 80.f;

public:
    CreatureAI() = default;
    CreatureAI(float _wander_cooldown_ms, float _wander_radius);
    virtual ~CreatureAI() = default;
    virtual void update(AIContext& ctx) = 0;

protected:
    void apply_movement(const AIContext& ctx) const;
    void tick_wander(const AIContext& ctx) const;
    void begin_chase(const AIContext& ctx) const;
};
