#pragma once

#include "core/ecs/components.hpp"
#include "systems/game_system.hpp"

// A simple physics system that moves rigid bodies and checks for collision
class PhysicsSystem : public GameSystem<PhysicsSystem> {
    int priority;
    float timer;
    float interval;
    CollisionCallback collision_callback;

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

    /**
     * Checks collisions of an entity against all other entities
     * @param entity The entity to check
     * @param position Its position from its motion component
     * @return true if it collides with any entity, false otherwise
     */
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

private:
    /**
     * Handles any post-collision actions on all entities with collisions in this step.
     * @param dt
     */
    void handle_collisions(float dt);
};
