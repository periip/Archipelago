#pragma once

#include <core/player.hpp>

#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "systems/creatures/behaviour_tree.hpp"
#include "systems/creatures/creature_ai_helpers.hpp"
#include "systems/creatures/creature_constants.hpp"

// Status nodes
struct IsLowHealth : BTNode {
    BTStatus tick(AIContext& ctx) override {
        if (!registry.healths.has(ctx.entity)) {
            return BTStatus::FAILURE;
        }

        if (registry.healths.get(ctx.entity).hp <= HEALTH_TO_FLEE_THRESHOLD) {
            // flee when low health
            return BTStatus::SUCCESS;
        }
        return BTStatus::FAILURE;
    }
};

struct IsNotFullHealth : BTNode {
    BTStatus tick(AIContext& ctx) override {
        if (!registry.healths.has(ctx.entity)) {
            return BTStatus::FAILURE;
        }

        const auto& [hp, max_hp] = registry.healths.get(ctx.entity);

        if (hp < max_hp) {
            // not full health
            return BTStatus::SUCCESS;
        }
        return BTStatus::FAILURE;
    }
};

struct IsPlayerInRange : BTNode {
    float radius;

    explicit IsPlayerInRange(float r) : radius(r) {}

    BTStatus tick(AIContext& ctx) override {
        if (ctx.dist_to_player <= radius) {
            // player is within the specified radius
            return BTStatus::SUCCESS;
        }
        return BTStatus::FAILURE;
    }
};

struct IsPlayerOutOfRange : BTNode {
    float radius;

    explicit IsPlayerOutOfRange(float r) : radius(r) {}

    BTStatus tick(AIContext& ctx) override {
        if (ctx.dist_to_player > radius) {
            // player is outside the specified radius
            return BTStatus::SUCCESS;
        }
        return BTStatus::FAILURE;
    }
};

struct IsPlayerAlive : BTNode {
    BTStatus tick(AIContext& /*ctx*/) override {
        if (g_player.dead()) {
            return BTStatus::FAILURE;
        }
        return BTStatus::SUCCESS;
    }
};

struct IsAggro : BTNode {
    BTStatus tick(AIContext& ctx) override {
        if (ctx.creature.is_aggro) {
            // currently aggro
            return BTStatus::SUCCESS;
        }
        return BTStatus::FAILURE;
    }
};

struct IsTriggered : BTNode {
    BTStatus tick(AIContext& ctx) override {
        if (ctx.creature.is_triggered) {
            // currently triggered
            return BTStatus::SUCCESS;
        }
        return BTStatus::FAILURE;
    }
};

// Action nodes
struct SetAggro : BTNode {
    BTStatus tick(AIContext& ctx) override {
        // once aggro, always aggro (unless we want to change this later)
        ctx.creature.is_aggro = true;
        return BTStatus::SUCCESS;
    }
};

struct SetTriggered : BTNode {
    BTStatus tick(AIContext& ctx) override {
        // once triggered, always triggered (unless we want to change this later)
        ctx.creature.is_triggered = true;
        return BTStatus::SUCCESS;
    }
};

struct FleeFromPlayer : BTNode {
    BTStatus tick(AIContext& ctx) override {
        // set fleeing state and target position opposite of player, then apply movement immediately
        const vec2 away = AIHelpers::safe_normalize(ctx.transform.position - ctx.player_pos);
        AIHelpers::set_fleeing(ctx, away * FLEE_DISTANCE);
        AIHelpers::apply_movement(ctx, ctx.creature.wander_cooldown);
        return BTStatus::SUCCESS;
    }
};

struct ChasePlayer : BTNode {
    BTStatus tick(AIContext& ctx) override {
        // set chasing state and target position towards player, then apply movement immediately
        ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(ctx.player_pos);
        AIHelpers::set_chasing(ctx);
        AIHelpers::apply_movement(ctx, ctx.creature.wander_cooldown);
        return BTStatus::SUCCESS;
    }
};

struct AttackPlayer : BTNode {
    // set attacking state (which will set velocity to 0), then apply damage in CreatureSystem based on attack cooldown
    BTStatus tick(AIContext& ctx) override {
        if (g_player.dead()) {
            AIHelpers::set_idle(ctx, WANDER_COOLDOWN);
            return BTStatus::FAILURE;
        }
        AIHelpers::set_attacking(ctx);
        return BTStatus::SUCCESS;
    }
};

struct StayIdle : BTNode {
    // set idle state and velocity 0, then do nothing else
    BTStatus tick(AIContext& ctx) override {
        AIHelpers::set_idle(ctx, WANDER_COOLDOWN);
        return BTStatus::SUCCESS;
    }
};

struct WanderAround : BTNode {
    // if wander cooldown is up, pick a new random target position within wander radius; then apply movement towards
    // target position
    BTStatus tick(AIContext& ctx) override {
        AIHelpers::tick_wander(ctx, WANDER_COOLDOWN, 80.f);
        AIHelpers::apply_movement(ctx, WANDER_COOLDOWN);
        return BTStatus::SUCCESS;
    }
};
