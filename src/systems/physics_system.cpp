#include "physics_system.hpp"

#include <iostream>

#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "player_control_system.hpp"

void PhysicsSystem::initialize(int a_priority) {
    logger = Logger("PhysicsSystem", LoggerCategory::System);
    GameSystem::initialize(a_priority);
    logger.info("Successfully initialized PhysicsSystem");
}

void PhysicsSystem::step(float dt) {
    auto& motion = g_player.motion();
    float step_seconds = dt / 1000.f;

    float dx = motion.velocity.x * step_seconds;
    motion.position.x += dx;
    auto& texture = registry.textures.get(g_player.entity());
    if (!Map::get_instance()->is_walkable(texture.get_size(),
                                          motion.position)) {
        motion.position.x -= dx;
    }

    float dy = motion.velocity.y * step_seconds;
    motion.position.y += dy;
    if (!Map::get_instance()->is_walkable(texture.get_size(),
                                          motion.position)) {
        motion.position.y -= dy;
    }
}
