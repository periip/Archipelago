// internal
#include "physics_system.hpp"

#include <iostream>

#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "player_control_system.hpp"

void PhysicsSystem::initialize(int a_priority) {
    // Initialize member variables

    // Don't forget to initialize a logger for the system. The name of the
    // logger helps you identify which system is logging messages.
    logger = Logger("PhysicsSystem");

    // !!!IMPORTANT!!!: remember to call base class initialization to finish off
    // the initialization process!
    GameSystem::initialize(a_priority);

    logger.info("Successfully initialized HelloSystem");
}

void PhysicsSystem::step(float dt) {
    // Move each entity that has motion (invaders, projectiles, and even towers
    // [they have 0 for velocity]) based on how much time has passed, this is to
    // (partially) avoid having entities move at different speed based on the
    // machine.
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
