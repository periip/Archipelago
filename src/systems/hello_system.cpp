#include "systems/hello_system.hpp"

#include <iostream>

#include "systems/world_system.hpp"

void HelloSystem::initialize(int a_priority, float a_interval) {
    // Initialize member variables
    interval = a_interval;
    timer = 0.0f;

    // Don't forget to initialize a logger for the system. The name of the
    // logger helps you identify which system is logging messages.
    logger = Logger("HelloSystem");

    // !!!IMPORTANT!!!: remember to call base class initialization to finish off
    // the initialization process!
    GameSystem::initialize(a_priority);

    logger.info("Successfully initialized HelloSystem");
}

void HelloSystem::step(float dt) {
    timer += dt;
    if (timer >= interval) {
        logger.info("Hello, World!");
        timer = 0.0f;
    }
    createPlayer();
}

void HelloSystem::createPlayer() {
    Player p = {vec2(0, 0), 10};
    p.position.x = 5;
    std::cout << "Player has position " << p.position.x <<std::endl;
}
