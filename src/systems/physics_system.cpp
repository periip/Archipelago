// internal
#include "physics_system.hpp"
#include <iostream>
#include "core/player.hpp"
#include "core/map.hpp"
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

void PhysicsSystem::step(float dt)
{
	// Move each entity that has motion (invaders, projectiles, and even towers [they have 0 for velocity])
	// based on how much time has passed, this is to (partially) avoid
	// having entities move at different speed based on the machine.
	auto& motion = g_player.motion();
    float step_seconds = dt / 1000.f;

    float dx = motion.velocity.x * step_seconds;
    motion.position.x += dx;
    Tile tile = Map::get_instance()->get_tile(motion.position);
    logger.info("TILE WHAT " + tile.Type);
    if (!Map::get_instance()->is_tile_walkable(motion.position)) {
        motion.position.x -= dx;
        motion.velocity.x = 0;
        return;
    }

    float dy = motion.velocity.y * step_seconds;
	motion.position.y += dy;

    if (!Map::get_instance()->is_tile_walkable(motion.position)) {
        motion.position.y -= dy;
        motion.velocity.y = 0;
        return;
    }
}