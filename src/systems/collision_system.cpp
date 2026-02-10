#include "collision_system.hpp"

#include <algorithm>
#include <cmath>

#include "core/ecs/registry.hpp"

void CollisionSystem::initialize(int a_priority) {
    logger = Logger("CollisionSystem", LoggerCategory::System);
    GameSystem::initialize(a_priority);
    logger.info("Successfully initialized Collision System");
}

void CollisionSystem::step(float dt) {
    (void)dt;
    // TODO(peyton): Collisions right now are just for the player and are calculated in
    // the physics system because we need to predict x and y directions
}

AABB CollisionSystem::get_world_aabb(AABB aabb, const vec2& position) {
    aabb.top_left += position;
    aabb.top_right += position;
    aabb.bottom_left += position;
    aabb.bottom_right += position;
    return aabb;
}

bool CollisionSystem::collides(const AABB& a, const AABB& b) {
    const float a_min_x = std::min(
        {a.top_left.x, a.top_right.x, a.bottom_left.x, a.bottom_right.x});
    const float a_max_x = std::max(
        {a.top_left.x, a.top_right.x, a.bottom_left.x, a.bottom_right.x});
    const float a_min_y = std::min(
        {a.top_left.y, a.top_right.y, a.bottom_left.y, a.bottom_right.y});
    const float a_max_y = std::max(
        {a.top_left.y, a.top_right.y, a.bottom_left.y, a.bottom_right.y});

    const float b_min_x = std::min(
        {b.top_left.x, b.top_right.x, b.bottom_left.x, b.bottom_right.x});
    const float b_max_x = std::max(
        {b.top_left.x, b.top_right.x, b.bottom_left.x, b.bottom_right.x});
    const float b_min_y = std::min(
        {b.top_left.y, b.top_right.y, b.bottom_left.y, b.bottom_right.y});
    const float b_max_y = std::max(
        {b.top_left.y, b.top_right.y, b.bottom_left.y, b.bottom_right.y});

    const bool overlap_x = a_min_x <= b_max_x && a_max_x >= b_min_x;
    const bool overlap_y = a_min_y <= b_max_y && a_max_y >= b_min_y;
    return overlap_x && overlap_y;
}
