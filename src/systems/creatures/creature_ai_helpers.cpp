#include "systems/creatures/creature_ai_helpers.hpp"

#include <queue>

#include "core/ecs/components.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/entity.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "creature_constants.hpp"
#include "glm/ext/vector_int2_sized.hpp"
#include "render/animation_state_handler.hpp"
#include "render/utilities.hpp"
#include "systems/creatures/creature_constants.hpp"
#include "systems/creatures/creatures_system.hpp"
#include "systems/physics/physics_system.hpp"

namespace {
static Logger logger = Logger("CreatureAIHelpers", LoggerCategory::Creature);
};

namespace AIHelpers {

const std::vector<i16vec2> dirs{{-1, 0}, {-1, 1}, {0, 1}, {1, 1}, {1, 0}, {1, -1}, {0, -1}, {-1, -1}};

enum class CellDirections : char { NONE = -1, LEFT, UP_LEFT, UP, UP_RIGHT, RIGHT, DOWN_RIGHT, DOWN, DOWN_LEFT };

struct PathfindNode {
    CellDirections last_dir = CellDirections::NONE;
    uint16_t dist = 0xffff;
};

template <class T>
using min_heap = std::priority_queue<T, std::vector<T>, std::greater<T>>;

// move the creature untill it gets to its desintation, set it to idle if it gets there
// check if it gets stuck
void apply_movement(const AIContext& ctx, float wander_cooldown_ms) {
    // Only allow movement during walk state
    if (ctx.creature.state != CreatureState::WALK) {
        return;
    }

    const bool final_pos_flag = ctx.creature.pathfind.path.empty();
    const vec2 move_position = final_pos_flag ? ctx.creature.target_position : vec2(ctx.creature.pathfind.path.back());

    const float dist_sq = distance2(move_position, ctx.transform.position);

    if (dist_sq > CLOSENESS_THRESHOLD) {
        const vec2 dir = move_position - ctx.transform.position;
        const vec2 next_pos = ctx.transform.position + (ctx.elapsed_ms / 1000.f) * ctx.motion.velocity;
        const float next_dist_sq = distance2(next_pos, move_position);
        // Check if the target position lies between the line segment of current position and next position
        if (dist_sq + 1e-3f < next_dist_sq && final_pos_flag) {
            // Set the velocity exactly to the target position to avoid overshooting and oscillation around the target
            // when close
            ctx.motion.velocity = (move_position - ctx.transform.position) / ctx.elapsed_ms / 1000.f;
        } else {
            ctx.motion.velocity = glm::normalize(dir) * ctx.creature.speed;
        }
    } else if (!final_pos_flag) {
        ctx.creature.pathfind.path.pop_back();
    } else {
        set_idle(ctx, wander_cooldown_ms);
    }
}

void reset_pathfind(const AIContext& ctx) {
    ctx.creature.pathfind.timer = 0.f;
}

void tick_pathfind(const AIContext& ctx) {
    if (glm::distance2(ctx.transform.position, g_player.transform().position) >= g_player.fov() * g_player.fov()) {
        return;
    }

    const float PATHFIND_TIME_LIMIT = 1.f / 120.f * 1000.f;
    ctx.creature.pathfind.timer -= ctx.elapsed_ms;
    if (ctx.creature.pathfind.timer <= 0 &&
        CreatureSystem::get_instance()->get_pathfind_timer() < PATHFIND_TIME_LIMIT) {
        ctx.creature.pathfind.timer =
            ctx.creature.pathfind.pathfind_period +
            Randomizer::get_instance()->get_random_float(0.f, ctx.creature.pathfind.pathfind_period);

        const auto pt = std::chrono::steady_clock::now();
        pathfind(ctx);
        const auto nt = std::chrono::steady_clock::now();

        const float elapsed_ms =
            static_cast<float>((std::chrono::duration_cast<std::chrono::microseconds>(nt - pt)).count()) / 1000.f;
        CreatureSystem::get_instance()->add_pathfind_timer(elapsed_ms);
    }
}

void pathfind(const AIContext& ctx, bool debug) {
    assert(MAX_MANHATTAN_DISTANCE % PATHFIND_STEP_SIZE == 0 &&
           "Pathfind depth must be divisible by step size to ensure correctness");
    const static int half_n = MAX_MANHATTAN_DISTANCE / PATHFIND_STEP_SIZE;
    const static int n = half_n * 2 + 1;
    static std::vector visited(static_cast<size_t>(n) * n, PathfindNode{});
    static min_heap<std::pair<uint16_t, i16vec2>> pq;

    assert(ctx.transform.parent.id() == 0 &&
           "Creature is attached to a parent but pathfinding assumes that transform does not attach to a parent");
    assert(registry.colliders.has(ctx.entity) && "Creature wants to pathfind but it has no colliders");

    const auto& man_dist = [](const i16vec2 a, const i16vec2 b) -> unsigned int {
        return std::abs(a.x - b.x) + std::abs(a.y - b.y);
    };
    const auto& heuristic = [](const i16vec2 a, const i16vec2 b) -> unsigned int {
        return std::max(std::abs(a.x - b.x), std::abs(a.y - b.y));
    };
    const auto& translate_box = [](AABB box, const vec2 offset) -> AABB {
        box.bottom_left += offset;
        box.bottom_right += offset;
        box.top_left += offset;
        box.top_right += offset;
        return box;
    };

    // If the distance is less than half a tile, do not update the path
    if (!ctx.creature.pathfind.path.empty() &&
        glm::distance2(ctx.creature.target_position, vec2(ctx.creature.pathfind.path.front())) <
            static_cast<float>(TILE_SIZE) * TILE_SIZE / 4) {
        return;
    }

    const i16vec2 start_pos(ctx.transform.position);
    const i16vec2 final_pos(ctx.creature.target_position);

    const auto& pos_to_idx = [&start_pos](const i16vec2 pos) -> unsigned int {
        const auto diff = pos - start_pos;
        assert(diff.x % PATHFIND_STEP_SIZE == 0 && diff.y % PATHFIND_STEP_SIZE == 0 &&
               "Position difference is not divisible by PATHFIND_STEP_SIZE");
        return (diff.x / PATHFIND_STEP_SIZE + half_n) * n + (diff.y / PATHFIND_STEP_SIZE + half_n);
    };

    // Reset path
    ctx.creature.pathfind.chosen_pos = i16vec2(0);
    ctx.creature.pathfind.path.clear();

    if (debug) {
        logger.debug("Creature %s with entity id %d attempting to pathfind from %s to %s", ctx.creature.type,
                     ctx.entity.id(), glm::to_string(start_pos), glm::to_string(final_pos));
    }

    const mat3& model_matrix = to_optimized_model_matrix(ctx.transform);
    const auto& collider = registry.colliders.get(ctx.entity);
    const AABB& world_aabb =
        PhysicsSystem::get_world_aabb(collider.mesh_bounds.find(CollisionType::MOVEMENT) != collider.mesh_bounds.end()
                                          ? collider.mesh_bounds.at(CollisionType::MOVEMENT).box
                                          : collider.box,
                                      model_matrix);

    // Initialize usual A* stuff
    std::fill(visited.begin(), visited.end(), PathfindNode{});
    while (!pq.empty()) {
        pq.pop();
    }
    pq.emplace(heuristic(start_pos, final_pos), start_pos);
    visited[pos_to_idx(start_pos)] = {CellDirections::NONE, 0};
    Transform new_transform = ctx.transform;
    Transform new_half_transform = ctx.transform;

    // Most of the time we can't reach the final position because there's an entity occupied
    // Instead, we find the closets reachable position
    auto closests_position = start_pos;

    while (!pq.empty()) {
        // Pop top element
        const auto [f, curr_pos] = pq.top();
        pq.pop();

        const auto magic = pos_to_idx(curr_pos);
        const auto g = visited[magic].dist;
        const auto h = heuristic(curr_pos, final_pos);
        const auto curr_man_dist = man_dist(curr_pos, final_pos);

        if (curr_man_dist < PATHFIND_STEP_SIZE &&
            !Map::get_instance()->is_collidable(
                translate_box(world_aabb, vec2(curr_pos - start_pos) + vec2(final_pos - curr_pos) * 0.25f)) &&
            !Map::get_instance()->is_collidable(
                translate_box(world_aabb, vec2(curr_pos - start_pos) + vec2(final_pos - curr_pos) * 0.5f))) {
            closests_position = curr_pos;
            break;
        }

        // We select the closests position based on closer manhanttan distance
        // If manhanttan distance is the same, pick the one with lower effort (lower)
        const auto closest_man_dist = man_dist(closests_position, final_pos);
        if (curr_man_dist > PATHFIND_STEP_SIZE &&
            (closest_man_dist > h || (closest_man_dist == h && visited[pos_to_idx(closests_position)].dist > g))) {
            closests_position = curr_pos;
        }

        // Early pruning
        if (f - h > g) {
            continue;
        }

        // Loop all 8 directions
        for (int i = 0; i < 8; i++) {
            const i16vec2 offset(dirs[i].x * PATHFIND_STEP_SIZE, dirs[i].y * PATHFIND_STEP_SIZE);
            const auto new_pos = curr_pos + offset;
            const auto new_magic = pos_to_idx(new_pos);
            // Always add one step of pathfind step size even if it's diagonal movement
            const auto new_g = g + PATHFIND_STEP_SIZE;
            const auto new_manhattan_distance = man_dist(start_pos, new_pos);
            if (new_manhattan_distance <= MAX_MANHATTAN_DISTANCE && new_g <= PATHFIND_DEPTH &&
                !Map::get_instance()->is_collidable(
                    translate_box(world_aabb, vec2(curr_pos - start_pos) + vec2(offset) * 0.333f)) &&
                !Map::get_instance()->is_collidable(
                    translate_box(world_aabb, vec2(curr_pos - start_pos) + vec2(offset) * 0.667f)) &&
                !Map::get_instance()->is_collidable(translate_box(world_aabb, vec2(curr_pos - start_pos + offset)))) {
                new_transform.position = curr_pos + offset;
                new_half_transform.position = vec2(curr_pos) + vec2(offset) * 0.5f;
                const bool physics_check = new_manhattan_distance > MAX_PHYSICS_CHECK_DISTANCE ||
                                           !PhysicsSystem::get_instance()->check_collisions(
                                               ctx.entity, new_transform, CollisionType::MOVEMENT, false) &&
                                               !PhysicsSystem::get_instance()->check_collisions(
                                                   ctx.entity, new_half_transform, CollisionType::MOVEMENT, false);
                // This tile is guaranteed to be traversable
                // Check if the position is not visited, or, the distance is more optimal
                if (physics_check && new_g < visited[new_magic].dist) {
                    // Visit that position
                    visited[new_magic] = {static_cast<CellDirections>(i), static_cast<uint16_t>(new_g)};
                    pq.emplace(visited[new_magic].dist + heuristic(new_pos, final_pos), new_pos);
                }
            }
        }
    }

    ctx.creature.pathfind.chosen_pos = closests_position;
    auto backtrack_pos = closests_position;
    std::vector<i16vec2>& ret = ctx.creature.pathfind.path;
    while (backtrack_pos != start_pos) {
        if (ret.size() > 2 &&
            man_dist(ret[ret.size() - 1], ret[ret.size() - 2]) == man_dist(ret[ret.size() - 1], backtrack_pos)) {
            ret.pop_back();
        }
        ret.emplace_back(backtrack_pos);

        // Visualize the path
        // auto e = Entity();
        // registry.transforms.emplace(e, backtrack_pos, 0.f, vec2(0.1f));
        // registry.sprites.insert(e, SpriteHandler::create_sprite("error", LayerType::EFFECTS));
        // registry.lifespans.insert(e, {1000});

        const auto offset = dirs[static_cast<int>(visited[pos_to_idx(backtrack_pos)].last_dir)];
        backtrack_pos = backtrack_pos - i16vec2(offset.x * PATHFIND_STEP_SIZE, offset.y * PATHFIND_STEP_SIZE);
    }

    if (debug) {
        logger.debug("Creature %s with entity id %d pathfinds from %s to %s (size: %d)", ctx.creature.type,
                     ctx.entity.id(), glm::to_string(start_pos), glm::to_string(closests_position), ret.size());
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
    reset_pathfind(ctx);
}

// Set the creature to Chasing state, update animation, and set target position towards player
void begin_chase(const AIContext& ctx) {
    set_chasing(ctx);
    ctx.creature.target_position = Map::get_instance()->get_closest_valid_position(ctx.player_pos);
}

// If the creature has been stuck for longer than the time limit, pick a new random target position within wander
// radius and set it to idle to reset movement
void check_stuckness(const AIContext& ctx, float) {
    if (ctx.creature.state != CreatureState::WALK || glm::length2(ctx.motion.velocity) < 1e-6f) {
        return;
    }

    // I don't know why we need two distance checks here
    const float culling_dist = 2 * RenderSystem::get_instance()->get_culling_radius();
    const float min_simulation_dist_2 = culling_dist * culling_dist;
    const float dist_to_player_sq = distance2(ctx.transform.position, ctx.player_pos);
    if (dist_to_player_sq > min_simulation_dist_2 || dist_to_player_sq > g_player.fov() * g_player.fov()) {
        return;
    }

    const float dist_moved_sq = distance2(ctx.transform.position, ctx.creature.last_position);
    if (dist_moved_sq < 1e-6f) {
        if (ctx.creature.timers.stuck_timer > 0.f) {
            // Do not reset last position as this is the reference point for checking stuckness
            ctx.creature.timers.stuck_timer -= ctx.elapsed_ms;
        } else {
            ctx.creature.timers.stuck_timer = STUCK_TIME_LIMIT;
            set_idle(ctx, 0.f);
            ctx.creature.pathfind.path.clear();
        }
    } else {
        // Reset timer
        ctx.creature.timers.stuck_timer = STUCK_TIME_LIMIT;
        ctx.creature.last_position = ctx.transform.position;
    }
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

// If the creature is close enough to its target position, set it to idle and reset the wander cooldown; otherwise,
// set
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
    reset_pathfind(ctx);
}

// Set the creature to walking state and update animation
void set_walking(const AIContext& ctx) {
    if (ctx.creature.state == CreatureState::WALK) {
        return;
    }

    // Push a walking animation
    push_animation(ctx, ctx.creature.state = CreatureState::WALK, true, true);
    reset_pathfind(ctx);
}

// Set the creature to Chasing state, update animation
void set_chasing(const AIContext& ctx) {
    if (ctx.creature.state == CreatureState::WALK) {
        return;
    }

    // Push a walking animation
    push_animation(ctx, ctx.creature.state = CreatureState::WALK, true, true);
    reset_pathfind(ctx);
}

// Set the creature to Attacking state, update animation, and set velocity to 0
void set_attacking(const AIContext& ctx) {
    if (ctx.creature.state == CreatureState::ATTACK) {
        return;
    }
    ctx.motion.velocity = {0.f, 0.f};

    // Push an attack animation
    push_animation(ctx, ctx.creature.state = CreatureState::ATTACK, false, true);
    reset_pathfind(ctx);
}

// Set the creature to Fleeing state, update animation, and set target position opposite of player
void set_fleeing(const AIContext& ctx) {
    if (ctx.creature.state == CreatureState::WALK) {
        return;
    }

    push_animation(ctx, ctx.creature.state = CreatureState::WALK, true, true);
    reset_pathfind(ctx);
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
