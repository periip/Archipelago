#pragma once

#include "core/common.hpp"
#include "core/config.hpp"
#include "core/logger.hpp"
#include "render/common.hpp"
#include "systems/game_system.hpp"

// A simple physics system that moves rigid bodies and checks for collision
class PhysicsSystem : public GameSystem<PhysicsSystem> {
    int priority;
    float timer;
    float interval;

public:
    /**
     * @brief Initialize the Hello System
     *
     * @param a_priority The priority of the system. The higher the priority the
     * sooner it gets executed first.

     */
    void initialize(int a_priority);
    /**
     * @brief Says hello every interval milliseconds
     *
     * @param dt
     */
    void step(float dt) override;
};
