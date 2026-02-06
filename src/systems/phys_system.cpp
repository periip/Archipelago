#include "systems/phys_system.hpp"

#include "core/ecs/ecs.hpp"
#include "core/ecs/registry.hpp"
#include "systems/collision_system.hpp"
#include <math.h>
#include <iostream>

void PhysSystem::make_regions(float region_size, vec2 world_size) {

    int index_x = 0;
    int index_y = 0;

    while (index_x * region_size <= world_size.x) {
        while (index_y * region_size <= world_size.y) {
            Entity e = Entity();
            WorldRegion& region = registry.world_regions.emplace(e);
            region.contained = std::vector<Entity>();
            region.region_id = e.id();
            region.region_coords = vec2(index_x, index_y);
            region.bottom = index_y * region_size;
            region.left = index_x * region_size;
            region.top = (index_y + 1) * region_size;
            region.right = (index_x + 1) * region_size;

            index_y++;
        }
        index_x++;
    }

}

void PhysSystem::initialize(int a_priority, float a_region_size, vec2 world_size) {
    // region_size = a_region_size;
    logger.info("Creating world regions");
    make_regions(a_region_size, world_size);
    logger.info("Created world regions");
    GameSystem::initialize(a_priority);
}

void PhysSystem::move(Entity& e, Motion& m, float dt) {

    // TO REVIEW
    // I am no good with pointers so i don't know if this will cause issues down the line
    m.previous = nullptr;
    Motion old = m;

    m.transform.position += vec3(m.velocity * 0.001f * dt, 0.0f);
    m.transform.rotation +=
        vec3(m.angular * (M_PI / 180.0f) * 0.001f * dt, 0.0f);

    m.previous = &old;
}

// bounding box recalculation
// TO REVIEW: is it worth adding a branch here to avoid recalculation for
// entities that did not move (e.g. velocity = {0,0}) ?
void PhysSystem::recalculate_bbox(Motion& m, BoundingBox& b) {

    vec2 center = m.transform.position;
    float size_x = abs(m.transform.scale.x) / 2.0f;
    float size_y = abs(m.transform.scale.y) / 2.0f;

    b.top = center.y + size_y;
    b.bottom = center.y - size_y;
    b.left = center.y - size_x;
    b.right = center.y + size_x;
}

bool PhysSystem::box_contained(BoundingBox& b, WorldRegion& w) {
    float box_a[] = {b.top, b.bottom, b.left, b.right};
    float box_b[] = {w.top, w.bottom, w.left, w.right};

    return collision_AABB(box_a, box_b);
}

/*
    This is currently a very expensive operation and i'm not sure
    how to first filter for only adjacent world regions cheaply
*/
void PhysSystem::update_region(Entity& e, BoundingBox& b) {
    auto& regions = registry.world_regions;

    unsigned int e_id = e.id();
    auto same_entity = [e_id](Entity& other) { return (e_id == other.id());
    };

    for (WorldRegion& w : regions.components) {
        bool contains = box_contained(b, w);
        auto w_loc = find(b.regions.begin(), b.regions.end(), w.region_id);
        bool included = (static_cast<int>(std::distance(b.regions.end(), w_loc)) == 0);

        if (contains && !included) {
            w.contained.push_back(e);
            b.regions.push_back(w.region_id);
            logger.info(
                format("Entity %d entered region %d", e.id(), w.region_id));
        } else if (!contains && included) {
            w.contained.erase(find_if(w.contained.begin(), w.contained.end(), same_entity));
            b.regions.erase(w_loc);
            logger.info(
                format("Entity %d exited region = %d ", e.id(), w.region_id));
        }
    }
}

void PhysSystem::setup_box(Entity& e, Motion& m) {
    BoundingBox b = BoundingBox {
        0.0f, 0.0f, 0.0f, 0.0f, std::vector<int>()
    };
    recalculate_bbox(m, b);
    update_region(e, b);
}

void PhysSystem::step(float dt) {
    auto& movings = registry.motions;
    for (Entity& entity : movings.entities) {
        Motion& motion = movings.get(entity);

        logger.info(format("Moving entity %d @ pos=(%f, %f)", entity.id(),
                        motion.transform.position.x, motion.transform.position.y));

        move(entity, motion, dt);

        logger.info(format("Moving entity %d to pos=(%f, %f)", entity.id(),
                           motion.transform.position.x, motion.transform.position.y));

        if (registry.bounding_boxes.has(entity)) {
            BoundingBox& box = registry.bounding_boxes.get(entity);

            logger.info(
                format("Entity %d detected to have bounding box, recalculating",
                       entity.id()));
            recalculate_bbox(motion, box);
            logger.info(
                format("Recalculated bounding box for entity %d ", entity.id()));

            logger.info(
                format("Updating region(s) for entity %d", entity.id()));
            update_region(entity, box);
            logger.info(
                format("Updated region(s) for entity %d", entity.id()));
        }
    }
}
