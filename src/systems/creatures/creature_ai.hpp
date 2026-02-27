#pragma once

#include "core/ecs/components.hpp"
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

    void apply_movement(const AIContext& ctx) const;
    void tick_wander(const AIContext& ctx) const;
    void begin_chase(const AIContext& ctx) const;
};