#include "systems/hello_system.hpp"

#include "systems/world_system.hpp"

void HelloSystem::initialize(int a_priority, float a_interval) {
    interval = a_interval;
    timer = 0.0f;
    logger = Logger("HelloSystem");
    // use the GameSystem template helper to register the concrete singleton
    GameSystem::initialize<HelloSystem>(a_priority);
}

void HelloSystem::step(float dt) {
    timer += dt;
    if (timer >= interval) {
        logger.info("Hello, World!");
        timer = 0.0f;
    }
}
