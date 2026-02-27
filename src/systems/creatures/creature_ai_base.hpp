#pragma once

#include "core/ecs/components.hpp"
#include "systems/creatures/creature_constants.hpp"

class CreatureAI {
public:
    virtual ~CreatureAI() = default;
    virtual void update(AIContext& ctx) = 0;

protected:
    // Pass explicit values; defaults live in CreatureDefinition::ai_params
    void apply_movement(AIContext& ctx, float reset_cooldown = WANDER_COOLDOWN);
    void tick_wander(AIContext& ctx, float cooldown_ms = WANDER_COOLDOWN, float wander_radius = 80.f);
    void begin_flee(AIContext& ctx, float flee_distance = 150.f);
    void begin_chase(AIContext& ctx);
};
