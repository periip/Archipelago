#pragma once

#include <core/player.hpp>

#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "systems/creatures/behaviour_tree.hpp"
#include "systems/creatures/creature_ai_helpers.hpp"
#include "systems/creatures/creature_constants.hpp"

inline Logger& get_decision_tree_logger() {
    static Logger logger = Logger("CreatureBTNodes", LoggerCategory::System);
    return logger;
}

// Status nodes
struct IsLowHealth : BTNode {
    float ratio;

    explicit IsLowHealth(float a_ratio = 0.1f) : ratio(a_ratio) {}

    BTStatus tick(AIContext& ctx) override {
        if (!registry.healths.has(ctx.entity)) {
            return BTStatus::FAILURE;
        }

        const auto& [hp, max_hp] = registry.healths.get(ctx.entity);
        if (hp <= std::max(1, static_cast<int>(static_cast<float>(max_hp) * ratio))) {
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
        if (g_player.dead()) {
            return BTStatus::FAILURE;
        }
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
        if (g_player.dead()) {
            return BTStatus::SUCCESS;
        }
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

struct IsPlayerDead : BTNode {
    BTStatus tick(AIContext& /*ctx*/) override {
        if (!g_player.dead()) {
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

struct IsNotAggro : BTNode {
    BTStatus tick(AIContext& ctx) override {
        if (!ctx.creature.is_aggro) {
            return BTStatus::SUCCESS;
        }
        return BTStatus::FAILURE;
    }
};

struct IsTriggered : BTNode {
    BTStatus tick(AIContext& ctx) override {
        if (registry.interacteds.has(ctx.entity)) {
            // currently triggered
            return BTStatus::SUCCESS;
        }
        return BTStatus::FAILURE;
    }
};

// Action nodes
struct SetAggro : BTNode {
    bool set_state;

    explicit SetAggro(bool state = true) : set_state(state) {}

    BTStatus tick(AIContext& ctx) override {
        ctx.creature.is_aggro = set_state;
        return BTStatus::SUCCESS;
    }
};

struct SetTriggered : BTNode {
    bool set_state;

    explicit SetTriggered(bool state = true) : set_state(state) {}

    BTStatus tick(AIContext& ctx) override {
        assert(!set_state && "SetTriggered to true should be implemented through interacted component");
        registry.interacteds.remove(ctx.entity);
        return BTStatus::SUCCESS;
    }
};

struct FleeFromPlayer : BTNode {
    BTStatus tick(AIContext& ctx) override {
        if (ctx.creature.state == CreatureState::ATTACK) {
            // if currently attacking, cannot flee
            return BTStatus::FAILURE;
        }

        // set fleeing state and target position opposite of player, then apply movement immediately
        ctx.creature.speed = static_cast<float>(creature_definitions[ctx.creature.type].speed) * 1.5f;
        const vec2 away = AIHelpers::safe_normalize(ctx.transform.position - ctx.player_pos);
        ctx.creature.target_position = ctx.transform.position + away * FLEE_DISTANCE;
        AIHelpers::set_fleeing(ctx);
        AIHelpers::apply_movement(ctx, 0.f);
        return BTStatus::SUCCESS;
    }
};

struct ChasePlayer : BTNode {
    BTStatus tick(AIContext& ctx) override {
        if (ctx.creature.state == CreatureState::ATTACK) {
            // if currently attacking, cannot chase
            return BTStatus::FAILURE;
        }

        // set chasing state and target position towards player, then apply movement immediately
        ctx.creature.speed = static_cast<float>(creature_definitions[ctx.creature.type].speed) * 2.f;
        ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(ctx.player_pos);
        AIHelpers::set_chasing(ctx);
        AIHelpers::apply_movement(ctx, 0.f);
        return BTStatus::SUCCESS;
    }
};

struct AttackPlayer : BTNode {
    // set attacking state (which will set velocity to 0), then apply damage in CreatureSystem based on attack cooldown
    BTStatus tick(AIContext& ctx) override {
        // If the player is dead cannot attack
        if (g_player.dead()) {
            AIHelpers::set_idle(ctx, WANDER_COOLDOWN);
            return BTStatus::FAILURE;
        }

        // If currently in the middle of an attack and cannot attack
        if (ctx.creature.state == CreatureState::ATTACK) {
            return BTStatus::SUCCESS;
        }

        if (ctx.creature.timers.attack_cooldown > 0.f) {
            // still in cooldown, cannot attack yet
            return BTStatus::FAILURE;
        }

        // TODO(Alex): add attack window duration for each mobs
        ctx.creature.timers.attack_timer = ATTACK_COOLDOWN;
        // TODO(Alex): add proper attack delay for each mobs
        ctx.creature.timers.hit_timer = ATTACK_COOLDOWN / 2.f;

        AIHelpers::set_attacking(ctx);
        return BTStatus::SUCCESS;
    }
};

struct FacePlayer : BTNode {
    // set attacking state (which will set velocity to 0), then apply damage in CreatureSystem based on attack cooldown
    BTStatus tick(AIContext& ctx) override {
        // If the player is dead cannot attack
        if (g_player.dead()) {
            return BTStatus::SUCCESS;
        }

        const float base_scale = creature_definitions[ctx.creature.type].scale;
        ctx.transform.scale.x = base_scale * sign(ctx.player_pos.x - ctx.transform.position.x);
        return BTStatus::SUCCESS;
    }
};

struct StayIdle : BTNode {
    // set idle state and velocity 0, then do nothing else
    BTStatus tick(AIContext& ctx) override {
        if (ctx.creature.state == CreatureState::ATTACK) {
            return BTStatus::FAILURE;
        }

        AIHelpers::set_idle(ctx, WANDER_COOLDOWN);
        return BTStatus::SUCCESS;
    }
};

struct WanderAround : BTNode {
    // if wander cooldown is up, pick a new random target position within wander radius; then apply movement towards
    // target position
    BTStatus tick(AIContext& ctx) override {
        if (ctx.creature.state == CreatureState::ATTACK) {
            // Block wandering if currently attacking
            return BTStatus::FAILURE;
        }

        ctx.creature.speed = static_cast<float>(creature_definitions[ctx.creature.type].speed);
        AIHelpers::tick_wander(ctx, WANDER_COOLDOWN, 80.f);
        AIHelpers::apply_movement(ctx, WANDER_COOLDOWN);
        return BTStatus::SUCCESS;
    }
};
