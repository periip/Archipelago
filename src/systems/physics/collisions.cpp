#include <algorithm>

#include "core/ecs/registry.hpp"
#include "physics_system.hpp"

AABB PhysicsSystem::get_world_aabb(AABB aabb, const vec2& position) {
    aabb.top_left += position;
    aabb.top_right += position;
    aabb.bottom_left += position;
    aabb.bottom_right += position;
    return aabb;
}

bool PhysicsSystem::collides(const AABB& a, const AABB& b) {
    const float a_min_x = std::min({a.top_left.x, a.top_right.x, a.bottom_left.x, a.bottom_right.x});
    const float a_max_x = std::max({a.top_left.x, a.top_right.x, a.bottom_left.x, a.bottom_right.x});
    const float a_min_y = std::min({a.top_left.y, a.top_right.y, a.bottom_left.y, a.bottom_right.y});
    const float a_max_y = std::max({a.top_left.y, a.top_right.y, a.bottom_left.y, a.bottom_right.y});

    const float b_min_x = std::min({b.top_left.x, b.top_right.x, b.bottom_left.x, b.bottom_right.x});
    const float b_max_x = std::max({b.top_left.x, b.top_right.x, b.bottom_left.x, b.bottom_right.x});
    const float b_min_y = std::min({b.top_left.y, b.top_right.y, b.bottom_left.y, b.bottom_right.y});
    const float b_max_y = std::max({b.top_left.y, b.top_right.y, b.bottom_left.y, b.bottom_right.y});

    const bool overlap_x = a_min_x <= b_max_x && a_max_x >= b_min_x;
    const bool overlap_y = a_min_y <= b_max_y && a_max_y >= b_min_y;
    return overlap_x && overlap_y;
}

bool PhysicsSystem::check_collisions(Entity entity, const vec2& position) {
    AABB aabb = registry.aabbs.get(entity);
    aabb = PhysicsSystem::get_world_aabb(aabb, position);

    for (size_t i = 0; i < registry.aabbs.size(); ++i) {
        Entity other = registry.aabbs.entities[i];
        if (other.id() == entity.id()) {
            continue;
        }
        const AABB& other_box = registry.aabbs.components[i];

        if (!registry.motions.has(other)) {
            continue;
        }

        const AABB other_aabb = PhysicsSystem::get_world_aabb(other_box, registry.motions.get(other).position);
        if (PhysicsSystem::collides(aabb, other_aabb)) {
            registry.collisions.emplace_with_duplicates(entity, other);
            // registry.collisions.emplace_with_duplicates(other, entity);
            // We exit early here which only allows one collision per step on a given
            // entity. We may decide to change this later.
            return true;
        }
    }

    return false;
}

void PhysicsSystem::handle_collisions(float /**dt**/) {
    for (size_t i = 0; i < registry.collisions.size(); i++) {
        const Entity entity = registry.collisions.entities[i];
        const Entity other = registry.collisions.components[i].other;

        collision_callback.invoke(entity, other);
    }

    // Clear all collisions before the next step.
    registry.collisions.clear();
}
