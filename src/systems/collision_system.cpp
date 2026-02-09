/*
 * @Brief calculates if two boxes overlap eachother via AABB
 *
 * @param box_a a size-4 array of floats describing top, bottom, left, right of
 * the first box
 * @param box_b a size-4 array of floats describing top, bottom, left, right of
 * the second box
 *
 * TO DISCUSS: is positive y downwards
 */

#include "systems/collision_system.hpp"

#include "core/common.hpp"
#include "core/ecs/registry.hpp"

bool collision_AABB(float box_a[], float box_b[]) {
    float top_a = box_a[0];
    float top_b = box_b[0];

    float bot_a = box_a[1];
    float bot_b = box_b[1];

    float left_a = box_a[2];
    float left_b = box_b[2];

    float right_a = box_a[3];
    float right_b = box_b[3];

    return ((left_a < right_b && right_a > left_b) &&
            (top_a > bot_b && bot_a < top_b));
}

// specific AABB for box-box collision
bool collision_BoxBox(BoundingBox& b, BoundingBox& b_other) {
    float box_a[] = {b.top, b.bottom, b.left, b.right};
    float box_b[] = {b_other.top, b_other.bottom, b_other.left, b_other.right};

    return collision_AABB(box_a, box_b);
}

// specific AABB for box-region collision
bool collision_BoxRegion(BoundingBox& b, WorldRegion& w) {
    float box_a[] = {b.top, b.bottom, b.left, b.right};
    float box_b[] = {w.top, w.bottom, w.left, w.right};

    return collision_AABB(box_a, box_b);
}

float CollisionSystem::get_depth(WorldObject& wm_1, WorldObject& wm_2) {
    float diffy = wm_1.previous->position.y - wm_2.previous->position.y;
    float diffx = wm_1.previous->position.x - wm_2.previous->position.x;

    return diffy * diffy + diffx * diffx;
}

void CollisionSystem::verify_contained(WorldRegion& region) {
    std::vector<Entity> verified = {};
    for (Entity e : region.contained) {
        if (registry.bounding_boxes.has(e)) {
            verified.push_back(e);
        }
    }
    region.contained = verified;
}

void CollisionSystem::initialize(int a_priority) {
    logger = Logger("Collision System", LoggerCategory::System);

    logger.info("Completed Collision System setup");

    GameSystem::initialize(a_priority);
}

bool CollisionSystem::get_can_collide(Entity& a, Entity& b) {
    if (a.id() == b.id()) {
        return false;
    }

    if (registry.collision_filters.has(a) &&
        registry.collision_filters.has(b)) {
        CollisionFilter& c_a = registry.collision_filters.get(a);
        CollisionFilter& c_b = registry.collision_filters.get(b);

        /*bool a_contains = !(std::distance(c_a.collides_with.end(),
         * find(c_a.collides_with.begin(), c) == 0);*/
        bool a_contains = contains(c_a.collides_with, c_b.layer);
        bool b_contains = contains(c_b.collides_with, c_a.layer);

        return (a_contains && b_contains);
    }
    return false;
}

void CollisionSystem::region_collisions(WorldRegion& region) {
    for (Entity& e : region.contained) {
        BoundingBox& b = registry.bounding_boxes.get(e);

        for (Entity& e_other : region.contained) {
            if (get_can_collide(e, e_other)) {
                BoundingBox& b_other = registry.bounding_boxes.get(e_other);

                float box_a[] = {b.top, b.bottom, b.left, b.right};
                float box_b[] = {b_other.top, b_other.bottom, b_other.left,
                                 b_other.right};

                if (collision_AABB(box_a, box_b)) {
                    /*logger.info(format(
                        "detected collision between entity %u and entity %u",
                       e.id(), e_other.id()));*/

                    WorldObject& wm_1 = registry.world_objects.get(e);
                    WorldObject& wm_2 = registry.world_objects.get(e_other);

                    float depth = get_depth(wm_1, wm_2);

                    Collision& c = registry.collisions.has(e)
                                       ? registry.collisions.get(e)
                                       : registry.collisions.emplace(e);

                    /*logger.info(format("logged collision @%f", depth));*/

                    c.collided_with[depth] = e_other;
                    if (depth > c.current_depth) {
                        c.current_depth = depth;
                    }

                    /*logger.info(format("Collision map size: %d",
                     * c.collided_with.size()));*/
                }
            }
        }
    }
}

void CollisionSystem::step(float dt) {
    for (WorldRegion& region : registry.world_regions.components) {
        if (region.contained.size() > 1) {
            verify_contained(region);
            /*logger.info(format("Calculating collisions for objects within
             * region id=%u", region.region_id));*/
            region_collisions(region);
        }
    }
}
