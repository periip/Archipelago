#include "collision_system.hpp"

void CollisionSystem::initialize(int a_priority) {
    logger = Logger("CollisionSystem", LoggerCategory::System);
    GameSystem::initialize(a_priority);
    logger.info("Successfully initialized Collision System");
}

void CollisionSystem::step(float dt) {}
