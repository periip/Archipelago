#pragma once

#include "systems/game_system.hpp"

// A simple AABB based collision system
class CollisionSystem : public GameSystem<CollisionSystem> {

public:
    /**
     * @brief Initialize the Collision System
     *
     * @param a_priority The priority of the system. The higher the priority the
     * sooner it gets executed first.
     */
    void initialize(int a_priority);

    /**
     * @brief Checks collisions on all entities
     *
     * @param dt
     */
    void step(float dt) override;
};
