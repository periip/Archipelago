#include "behaviour_tree_nodes.hpp"

#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "systems/creatures/behaviour_tree_nodes.hpp"
#include "systems/creatures/creature_ai_helpers.hpp"
#include "systems/creatures/creature_constants.hpp"

namespace {
static Logger logger = Logger("CreatureBTNodes", LoggerCategory::System);
};

// Status nodes
IsLowHealth::IsLowHealth(float a_ratio) : ratio(a_ratio) {}

BTStatus IsLowHealth::tick(AIContext& ctx) {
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

BTStatus IsNotFullHealth::tick(AIContext& ctx) {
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

// IsPlayerInRange
IsPlayerInRange::IsPlayerInRange(float r) : radius(r) {}

BTStatus IsPlayerInRange::tick(AIContext& ctx) {
    if (g_player.dead()) {
        return BTStatus::FAILURE;
    }
    if (ctx.dist_to_player <= radius) {
        // player is within the specified radius
        return BTStatus::SUCCESS;
    }
    return BTStatus::FAILURE;
}

// IsPlayerOutOfRange
IsPlayerOutOfRange::IsPlayerOutOfRange(float r) : radius(r) {}

BTStatus IsPlayerOutOfRange::tick(AIContext& ctx) {
    if (g_player.dead()) {
        return BTStatus::SUCCESS;
    }
    if (ctx.dist_to_player > radius) {
        // player is outside the specified radius
        return BTStatus::SUCCESS;
    }
    return BTStatus::FAILURE;
}

BTStatus IsPlayerAlive::tick(AIContext& /*ctx*/) {
    if (g_player.dead()) {
        return BTStatus::FAILURE;
    }
    return BTStatus::SUCCESS;
}

BTStatus IsPlayerDead::tick(AIContext& /*ctx*/) {
    if (!g_player.dead()) {
        return BTStatus::FAILURE;
    }
    return BTStatus::SUCCESS;
}

BTStatus IsAggro::tick(AIContext& ctx) {
    if (ctx.creature.is_aggro) {
        // currently aggro
        return BTStatus::SUCCESS;
    }
    return BTStatus::FAILURE;
}

BTStatus IsNotAggro::tick(AIContext& ctx) {
    if (!ctx.creature.is_aggro) {
        return BTStatus::SUCCESS;
    }
    return BTStatus::FAILURE;
}

BTStatus IsTriggered::tick(AIContext& ctx) {
    if (registry.interacteds.has(ctx.entity)) {
        // currently triggered
        return BTStatus::SUCCESS;
    }
    return BTStatus::FAILURE;
}

// Action nodes
SetAggro::SetAggro(bool state) : set_state(state) {}

BTStatus SetAggro::tick(AIContext& ctx) {
    ctx.creature.is_aggro = set_state;
    if (registry.player_attackeds.has(ctx.entity)) {
        registry.player_attackeds.remove(ctx.entity);
    }
    // It doesn't matter whether the state is true or not - the cooldown has to be reset anyways
    ctx.creature.timers.deaggro_timer = DEAGGRO_COOLDOWN;
    return BTStatus::SUCCESS;
}

SetTriggered::SetTriggered(bool state) : set_state(state) {}

BTStatus SetTriggered::tick(AIContext& ctx) {
    if (set_state) {
        assert(registry.interacteds.has(ctx.entity) &&
               "SetTriggered to true should be implemented through interacted component");
        ctx.creature.timers.detrigger_timer = DEAGGRO_COOLDOWN;
    } else {
        registry.interacteds.remove(ctx.entity);
    }
    return BTStatus::SUCCESS;
}

BTStatus FleeFromPlayer::tick(AIContext& ctx) {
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

BTStatus ChasePlayer::tick(AIContext& ctx) {
    if (ctx.creature.state == CreatureState::ATTACK) {
        // if currently attacking, cannot chase
        return BTStatus::FAILURE;
    }

    // set chasing state and target position towards player, then apply movement immediately
    ctx.creature.speed = static_cast<float>(creature_definitions[ctx.creature.type].speed) * 2.f;
    ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(ctx.player_pos);
    AIHelpers::set_chasing(ctx);
    AIHelpers::tick_pathfind(ctx);
    AIHelpers::apply_movement(ctx, 0.f);
    return BTStatus::SUCCESS;
}

BTStatus AttackPlayer::tick(AIContext& ctx) {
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
        // to avoid walking, we need to return success here
        return BTStatus::SUCCESS;
    }

    // TODO(Alex): add attack window duration for each mobs
    ctx.creature.timers.attack_timer = ATTACK_COOLDOWN;
    // TODO(Alex): add proper attack delay for each mobs
    ctx.creature.timers.hit_timer = ATTACK_COOLDOWN / 2.f;

    AIHelpers::set_attacking(ctx);
    return BTStatus::SUCCESS;
}

BTStatus FacePlayer::tick(AIContext& ctx) {
    // If the player is dead cannot attack
    if (g_player.dead()) {
        return BTStatus::SUCCESS;
    }

    const float base_scale = creature_definitions[ctx.creature.type].scale;
    ctx.transform.scale.x = base_scale * sign(ctx.player_pos.x - ctx.transform.position.x);
    return BTStatus::SUCCESS;
}

BTStatus StayIdle::tick(AIContext& ctx) {
    if (ctx.creature.state == CreatureState::ATTACK) {
        return BTStatus::FAILURE;
    }

    AIHelpers::set_idle(ctx, WANDER_COOLDOWN);
    return BTStatus::SUCCESS;
}

BTStatus WanderAround::tick(AIContext& ctx) {
    if (ctx.creature.state == CreatureState::ATTACK) {
        // Block wandering if currently attacking
        return BTStatus::FAILURE;
    }

    ctx.creature.speed = static_cast<float>(creature_definitions[ctx.creature.type].speed);
    AIHelpers::tick_wander(ctx, WANDER_COOLDOWN, 80.f);
    AIHelpers::tick_pathfind(ctx);
    AIHelpers::apply_movement(ctx, WANDER_COOLDOWN);
    return BTStatus::SUCCESS;
}

BTStatus DecayAggro::tick(AIContext& ctx) {
    if (ctx.creature.timers.deaggro_timer <= 0.f) {
        ctx.creature.is_aggro = false;
    }
    return BTStatus::SUCCESS;
}

BTStatus DecayTrigger::tick(AIContext& ctx) {
    if (ctx.creature.timers.detrigger_timer <= 0.f) {
        assert(registry.interacteds.has(ctx.entity) && "Entity is not triggered");
        registry.interacteds.remove(ctx.entity);
    }
    return BTStatus::SUCCESS;
}

BTStatus IsPlayerAttacked::tick(AIContext& ctx) {
    return registry.player_attackeds.has(ctx.entity) ? BTStatus::SUCCESS : BTStatus::FAILURE;
}
