#include "physics_system.hpp"

#include <iostream>

#include "collision_system.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "player_control_system.hpp"

static bool check_collisions();

void PhysicsSystem::initialize(int a_priority) {
    logger = Logger("PhysicsSystem", LoggerCategory::System);
    GameSystem::initialize(a_priority);
    logger.info("Successfully initialized PhysicsSystem");
}

void PhysicsSystem::step(float dt) {
    auto& motion = g_player.motion();
    float const step_seconds = dt / 1000.f;

    float const dx = motion.velocity.x * step_seconds;
    motion.position.x += dx;
    auto& texture = registry.textures.get(g_player.entity());
    if (!Map::get_instance()->is_walkable(texture.get_size(),
                                          motion.position) ||
        check_collisions()) {
        motion.position.x -= dx;
    }

    float const dy = motion.velocity.y * step_seconds;
    motion.position.y += dy;
    if (!Map::get_instance()->is_walkable(texture.get_size(),
                                          motion.position) ||
        check_collisions()) {
        motion.position.y -= dy;
    }
}

// TODO(peyton): This only checks collisions against the player, will need to be changed
// later to support enemies
static bool check_collisions() {
    Entity player_entity = g_player.entity();
    AABB player_aabb = g_player.bounding_box();
    player_aabb = CollisionSystem::get_world_aabb(
        player_aabb, registry.motions.get(player_entity).position);

    for (size_t i = 0; i < registry.aabbs.size(); ++i) {
        Entity other = registry.aabbs.entities[i];
        if (other.id() == player_entity.id()) {
            continue;
        }
        const AABB& other_box = registry.aabbs.components[i];

        if (!registry.motions.has(other)) {
            continue;
        }

        AABB const other_aabb = CollisionSystem::get_world_aabb(other_box, registry.motions.get(other).position);
        if (CollisionSystem::collides(player_aabb, other_aabb)) {
            return true;
        }
    }

    return false;
}
