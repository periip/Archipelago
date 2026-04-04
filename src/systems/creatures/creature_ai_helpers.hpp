#pragma once

#include "core/ecs/components.hpp"
#include "systems/creatures/creature_constants.hpp"
#include "systems/creatures/creatures_system.hpp"

namespace AIHelpers {

const uint16_t PATHFIND_STEP_SIZE = 12;
const uint16_t PATHFIND_DEPTH = 576;
const uint16_t MAX_MANHATTAN_DISTANCE = 384;
const uint16_t MAX_PHYSICS_CHECK_DISTANCE = PATHFIND_STEP_SIZE * 6;

void apply_movement(const AIContext& ctx, float wander_cooldown_ms);
void reset_pathfind(const AIContext& ctx);
void tick_pathfind(const AIContext& ctx);
void pathfind(const AIContext& ctx, bool debug = false);
void tick_wander(const AIContext& ctx, float wander_cooldown_ms, float wander_radius);

void begin_chase(const AIContext& ctx);
void check_stuckness(const AIContext& ctx, float wander_radius);
void push_animation(const AIContext& ctx, CreatureState state, bool loop, bool reset_stack);
void set_idle(const AIContext& ctx, float wander_cooldown_ms);
void set_walking(const AIContext& ctx);
void set_chasing(const AIContext& ctx);
void set_attacking(const AIContext& ctx);
void set_fleeing(const AIContext& ctx);
void set_dying(const AIContext& ctx);
bool is_death_animation_done(const AIContext& ctx);
vec2 safe_normalize(vec2 v);

}  // namespace AIHelpers
