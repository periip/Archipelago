#pragma once

#include "../core/common.hpp"
#include "core/ecs/components.hpp"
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

    /**
     * @param aabb the entities relative aabb
     * @param position the position of the entity to offset
     * @return the absolute world position of the aabb relative to the entities
     * position
     */
    static AABB get_world_aabb(AABB aabb, const vec2& position);
    static bool collides(const AABB& a, const AABB& b);
};
