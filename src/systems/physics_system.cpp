// internal
#include "physics_system.hpp"
#include <iostream>
#include "core/player.hpp"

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
	motion.position += motion.velocity * step_seconds;

}