#pragma once

#include "core/ecs/components.hpp"
#include "systems/creatures/creature_constants.hpp"

struct AIContext {
    Entity entity;
    Creature& creature;
    const Transform& transform;
    Motion& motion;
    const vec2& player_pos;
    float dist_to_player;
    float elapsed_ms;
};

using AIUpdate = std::function<void(AIContext&)>;

class CreatureAI {
public:
    CreatureAI() = default;
    CreatureAI(float wander_cooldown_ms, float wander_radius);
    virtual ~CreatureAI() = default;
    virtual void update(AIContext& ctx) = 0;

protected:
    float wander_cooldown_ms = WANDER_COOLDOWN;
    float wander_radius = 80.f;

    // Applies the movement of the creature towards its target position. Also updates the animation state of the
    // creature
    void apply_movement(const AIContext& ctx) const;

    // Updates the target position of the creature to a random position within wander_radius of its curr position
    // position
    void tick_wander(const AIContext& ctx) const;

    // Updates the target position of the creature to the player's position
    void begin_chase(const AIContext& ctx) const;

    void set_idle(const AIContext& ctx) const;
    void set_walking(const AIContext& ctx) const;
    void set_chasing(const AIContext& ctx) const;
    void set_attacking(const AIContext& ctx) const;
    void set_fleeing(const AIContext& ctx, vec2 direction) const;
    void check_stuckness(const AIContext& ctx) const;
    vec2 safe_normalize(vec2 v);
};
