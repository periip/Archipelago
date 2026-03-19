#pragma once

#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "render/animation_state_handler.hpp"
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
        if (ctx.creature.state == CreatureState::ATTACK) {
            // if currently attacking, cannot flee
            return BTStatus::FAILURE;
        }

        // set fleeing state and target position opposite of player, then apply movement immediately
        const vec2 away = AIHelpers::safe_normalize(ctx.transform.position - ctx.player_pos);
        AIHelpers::set_fleeing(ctx, away * FLEE_DISTANCE);
        AIHelpers::apply_movement(ctx, ctx.creature.timers.wander_cooldown);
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
        ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(ctx.player_pos);
        AIHelpers::set_chasing(ctx);
        AIHelpers::apply_movement(ctx, ctx.creature.timers.wander_cooldown);
        return BTStatus::SUCCESS;
    }
};

struct AttackPlayer : BTNode {
    // set attacking state (which will set velocity to 0), then apply damage in CreatureSystem based on attack cooldown
    BTStatus tick(AIContext& ctx) override {
        // If currently in the middle of an attack, do not update attack cooldown and cannot attack
        if (ctx.creature.timers.attack_timer > 0.f) {
            return BTStatus::FAILURE;
        }

        // Reduce the cooldown timer
        ctx.creature.timers.attack_cooldown -= ctx.elapsed_ms;
        if (ctx.creature.timers.attack_cooldown > 0.f) {
            // still in cooldown, cannot attack yet
            return BTStatus::FAILURE;
        }

        // TODO(Alex): add unique attack cooldown for each mobs
        ctx.creature.timers.attack_cooldown = ATTACK_COOLDOWN;
        // TODO(Alex): add attack window duration for each mobs
        ctx.creature.timers.attack_timer = ATTACK_COOLDOWN;
        // TODO(Alex): add attack delay for each mobs
        ctx.creature.timers.hit_timer = ATTACK_COOLDOWN / 2.f;
        AIHelpers::set_attacking(ctx);

        // Push an attack animation
        const auto& def = creature_definitions[ctx.creature.type];
        auto it = def.textures.find(CreatureState::ATTACK);
        if (it == def.textures.end()) {
            assert(it != def.textures.end() && "Creature must have IDLE fallback texture");
            get_decision_tree_logger().warn(
                "Creature '%s' has no ATTACK texture, using IDLE texture as fallback check creatures.json", def.name);
            it = def.textures.find(CreatureState::IDLE);
        }
        assert(registry.animates.has(ctx.entity) && "Creature must have Animate component to play attack animation");
        const SpriteSheetInfo& attack_info = it->second;
        AnimationStateHandler::add_animate_item(registry.animates.get(ctx.entity), registry.sprites.get(ctx.entity),
                                                attack_info.path, false, def.anim_interval, attack_info.row, 0, true);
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
