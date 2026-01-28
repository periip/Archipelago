#pragma once

#include "core/logger.hpp"
#include "systems/game_system.hpp"

/**
 * @brief A system for saying hello periodically to the console.
 * For demonstrating how the GameSystem class is used.
 */
class HelloSystem : public GameSystem, public Singleton<HelloSystem> {
    int priority;
    float timer;
    float interval;

public:
    void initialize(int a_priority, float a_interval) {
        interval = a_interval;
        timer = 0.0f;
        logger = Logger("HelloSystem");
        GameSystem::initialize<HelloSystem>(a_priority);
    }

    void step(float dt) override {
        timer += dt;

        if (timer >= interval) {
            logger.info("Hello, World!");
            timer = 0.0f;
        }
    };
};