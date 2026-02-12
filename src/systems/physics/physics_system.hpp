#pragma once

#include "core/ecs/components.hpp"
#include "systems/game_system.hpp"

// A simple physics system that moves rigid bodies and checks for collision
class PhysicsSystem : public GameSystem<PhysicsSystem> {
    int priority;
    float timer;
    float interval;

public:
    /**
     * @brief Initialize the Physics System
     *
     * @param a_priority The priority of the system. The higher the priority the
     * sooner it gets executed first.

     */
    void initialize(int a_priority) override;
    /**
     * @brief Simulates physics on all physics based entities in the world.
     *
     * @param dt
     */
    void step(float dt) override;

    static bool check_collisions(Entity entity, const vec2& position);

    /**
     * Checks if the two passed AABBs collide with each other
     */
    static bool collides(const AABB& a, const AABB& b);

    /**
     * @param aabb the entities relative aabb
     * @param position the position of the entity to offset
     * @return the absolute world position of the aabb relative to the entities
     * position
     */
    static AABB get_world_aabb(AABB aabb, const vec2& position);
};
