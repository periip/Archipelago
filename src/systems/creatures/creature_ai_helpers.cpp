#include "systems/creatures/creature_ai_helpers.hpp"

#include "core/ecs/components.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/randomizer.hpp"
#include "render/animation_state_handler.hpp"
#include "systems/creatures/creature_constants.hpp"

namespace {
static Logger logger = Logger("CreatureAIHelpers", LoggerCategory::Creature);
};

namespace AIHelpers {

// move the creature untill it gets to its desintation, set it to idle if it gets there
// check if it gets stuck
void apply_movement(const AIContext& ctx, float wander_cooldown_ms) {
    // Only allow movement during walk state
    if (ctx.creature.state != CreatureState::WALK) {
        return;
    }

    const float dist_sq = distance2(ctx.creature.target_position, ctx.transform.position);

    if (dist_sq > CLOSENESS_THRESHOLD) {
        const vec2 dir = ctx.creature.target_position - ctx.transform.position;
        const vec2 next_pos = ctx.transform.position + ctx.elapsed_ms * ctx.motion.velocity;
        const float next_dist_sq = distance2(next_pos, ctx.creature.target_position);
        // Check if the target position lies between the line segment of current position and next position
        if (dist_sq + 1e-3f < next_dist_sq) {
            // Set the velocity exactly to the target position to avoid overshooting and oscillation around the target
            // when close
            ctx.motion.velocity = (ctx.creature.target_position - ctx.transform.position) / ctx.elapsed_ms;
        } else {
            ctx.motion.velocity = glm::normalize(dir) * ctx.creature.speed;
        }
    } else {
        set_idle(ctx, wander_cooldown_ms);
    }
}

// If wander cooldown is up, pick a new random target position within wander radius
void tick_wander(const AIContext& ctx, float wander_cooldown_ms, float wander_radius) {
    // Only allow wandering during idle state
    if (ctx.creature.state != CreatureState::IDLE) {
        return;
    }

    // Do not allow wandering until the cooldown is over
    if (ctx.creature.timers.wander_cooldown > 0.f) {
        return;
    }

    // Change to walking state
    ctx.creature.timers.wander_cooldown = wander_cooldown_ms;
    set_walking(ctx);

    const float angle = Randomizer::get_random_float(0.f, 2.f * M_PI);
    const float radius = Randomizer::get_random_float(1.f, wander_radius);
    const vec2 candidate = ctx.transform.position + vec2(cos(angle), sin(angle)) * radius;
    ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(candidate);
}

// Set the creature to Chasing state, update animation, and set target position towards player
void begin_chase(const AIContext& ctx) {
    set_chasing(ctx);
    ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(ctx.player_pos);
}

// If the creature has been stuck for longer than the time limit, pick a new random target position within wander radius
// and set it to idle to reset movement
void check_stuckness(const AIContext& ctx, float wander_radius) {
    if (ctx.creature.timers.stuck_timer > 0.f) {
        return;
    }

    ctx.creature.timers.stuck_timer = STUCK_TIME_LIMIT;
    const float dist_moved_sq = distance2(ctx.transform.position, ctx.creature.last_position);
    if (dist_moved_sq < STUCK_THRESHOLD) {
        const float angle = Randomizer::get_random_float(0.f, 2.f * M_PI);
        const vec2 candidate = ctx.transform.position + vec2(cos(angle), sin(angle)) * wander_radius;
        ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(candidate);
        set_idle(ctx, WANDER_COOLDOWN);
    }
    ctx.creature.last_position = ctx.transform.position;
}

void push_animation(const AIContext& ctx, CreatureState state, bool loop, bool reset_stack) {
    const auto& def = creature_definitions[ctx.creature.type];
    auto it = def.textures.find(state);
    if (it == def.textures.end()) {
        logger.warn("Creature '%s' missing animation for state %d, falling back to IDLE", def.name,
                    static_cast<int>(state));

        it = def.textures.find(CreatureState::IDLE);
        if (it == def.textures.end()) {
            logger.error("Creature '%s' has no IDLE animation!", def.name);
            return;
        }
    }
    assert(registry.animates.has(ctx.entity) && "Creature must have Animate component to play animation");
    const SpriteSheetInfo& info = it->second;

    auto& animate = registry.animates.get(ctx.entity);
    auto& sprite = registry.sprites.get(ctx.entity);
    if (reset_stack) {
        while (animate.item_stack.size() > 1) {
            AnimationStateHandler::pop_animate_item(animate, sprite);
        }
    }
    AnimationStateHandler::add_animate_item(animate, sprite, info.path, loop, def.anim_interval, info.row, 0, true);
}

// If the creature is close enough to its target position, set it to idle and reset the wander cooldown; otherwise, set
void set_idle(const AIContext& ctx, float wander_cooldown_ms) {
    if (ctx.creature.state == CreatureState::IDLE) {
        return;
    }

    ctx.creature.state = CreatureState::IDLE;
    ctx.motion.velocity = {0.f, 0.f};
    ctx.creature.timers.wander_cooldown = wander_cooldown_ms;

    // Clear the stack
    auto& animate = registry.animates.get(ctx.entity);
    auto& sprite = registry.sprites.get(ctx.entity);
    while (animate.item_stack.size() > 1) {
        AnimationStateHandler::pop_animate_item(animate, sprite);
    }
}

// Set the creature to walking state and update animation
void set_walking(const AIContext& ctx) {
    if (ctx.creature.state == CreatureState::WALK) {
        return;
    }

    // Push a walking animation
    push_animation(ctx, ctx.creature.state = CreatureState::WALK, true, true);
}

// Set the creature to Chasing state, update animation
void set_chasing(const AIContext& ctx) {
    if (ctx.creature.state == CreatureState::WALK) {
        return;
    }

    // Push a walking animation
    push_animation(ctx, ctx.creature.state = CreatureState::WALK, true, true);
}

// Set the creature to Attacking state, update animation, and set velocity to 0
void set_attacking(const AIContext& ctx) {
    if (ctx.creature.state == CreatureState::ATTACK) {
        return;
    }
    ctx.motion.velocity = {0.f, 0.f};

    // Push an attack animation
    if (ctx.entity.id() == 438) {
        logger.debug("Setting creature %d to ATTACK state", ctx.entity.id());
    }
    push_animation(ctx, ctx.creature.state = CreatureState::ATTACK, false, true);
}

// Set the creature to Fleeing state, update animation, and set target position opposite of player
void set_fleeing(const AIContext& ctx) {
    if (ctx.creature.state == CreatureState::WALK) {
        return;
    }

    push_animation(ctx, ctx.creature.state = CreatureState::WALK, true, true);
}

// Set the creature to Dying state, play death animation once (no loop)
void set_dying(const AIContext& ctx) {
    if (ctx.creature.state == CreatureState::DEAD) {
        return;
    }
    ctx.motion.velocity = {0.f, 0.f};

    // Immediately swap sprite to dead texture frame 0 before push to eliminate flicker
    const auto& def = creature_definitions[ctx.creature.type];
    const auto it = def.textures.find(CreatureState::DEAD);
    if (it != def.textures.end() && registry.sprites.has(ctx.entity) && registry.animates.has(ctx.entity)) {
        auto& sprite = registry.sprites.get(ctx.entity);
        auto& animate = registry.animates.get(ctx.entity);
        const Texture& dead_tex = RenderSystem::get_instance()->query_texture(it->second.path);
        SpriteHandler::set_texture_of_sprite(sprite, dead_tex, it->second.row, 0);
        animate.timer = def.anim_interval;
    }

    push_animation(ctx, ctx.creature.state = CreatureState::DEAD, false, true);
}

bool is_death_animation_done(const AIContext& ctx) {
    if (!registry.animates.has(ctx.entity)) {
        return true;
    }
    const auto& animate = registry.animates.get(ctx.entity);
    // Death anim was pushed on top; once it completes and gets popped, stack returns to size 1
    return animate.item_stack.size() <= 1;
}

// If the vector is very small, return a default direction to avoid instability in movement logic
vec2 safe_normalize(vec2 v) {
    if (glm::length2(v) < MIN_DIR_LEN_SQ) {
        return {1.0f, 0.0f};
    }
    return glm::normalize(v);
}

}  // namespace AIHelpers
