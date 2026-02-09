#include "systems/phys_system.hpp"
#include "core/ecs/ecs.hpp"
#include "core/ecs/registry.hpp"
#include "systems/collision_system.hpp"
#include <math.h>
#include <iostream>
#include <sstream>
#include "core/map.hpp"
#include "core/player.hpp"

void PhysSystem::make_regions(float region_size, vec2 world_size) {


    for (int x = 0; x * region_size <= world_size.x; x++) {
        for (int y = 0; y * region_size <= world_size.y; y++) {
            /*logger.info(format("Creating for coords @ %d, %d", x, y));*/

            Entity e = Entity();
            WorldRegion region = {e.id(),
                                  vec2(x, y),
                                  (y + 1) * region_size,
                                  (y + 0) * region_size,
                                  (x + 0) * region_size,
                                  (x + 1) * region_size};
            /*WorldRegion& region = registry.world_regions.emplace(e);*/
            registry.world_regions.insert(e, region);

            /*logger.info(format("Created world region @%f, %f with id=%u", region.left,
                               region.bottom, region.region_id));*/
        }
    }
}

void PhysSystem::initialize(int a_priority, float a_region_size, vec2 world_size, float a_interval) {
    // region_size = a_region_size;
    logger = Logger("Physics System", LoggerCategory::System);

    interval = a_interval;

    logger.info("Creating world regions");
    make_regions(a_region_size, world_size);
    logger.info(format("Created %d world regions", registry.world_regions.components.size()));
    GameSystem::initialize(a_priority);
}

void PhysSystem::move(WorldObject& wm, Movement& m, float dt, Entity e) {

    // TO REVIEW
    // I am no good with pointers so i don't know if this will cause issues down
    // the line
    wm.previous = nullptr;
    m.previous = nullptr;
    WorldObject wm_old = wm;
    Movement m_old = m;

    float dx = m.velocity.x * 0.001f * dt;
    float dy = m.velocity.y * 0.001f * dt;

    wm.position.x += dx;
    if (e== g_player.entity()) { // Hack right now, just skipping player since player movement handled differently
        auto& texture = registry.textures.get(g_player.entity());
        if (!Map::get_instance()->is_walkable(texture.get_size(),
                                            wm.position)) {
            wm.position.x -= dx;
        }
    }

    wm.position.y += dy;
    if (e == g_player.entity()) { // Hack right now, just skipping player since player movement handled differently
        auto& texture = registry.textures.get(g_player.entity());
        if (!Map::get_instance()->is_walkable(texture.get_size(),
                                            wm.position)) {
            wm.position.y -= dy;
        }
    }

     // Apply acceleration to velocity
    wm.angle += m.angular_v * interval * dt;

    m.velocity += m.accel_v * interval * dt;
    m.angular_v += m.accel_a * interval * dt;

    wm.previous = &wm_old;
    m.previous = &m_old;
}

// bounding box recalculation
// TO REVIEW: is it worth adding a branch here to avoid recalculation for
// entities that did not move (e.g. velocity = {0,0}) ?
void PhysSystem::recalculate_bbox(WorldObject& wm, BoundingBox& b) {

    vec2 center = wm.position;
    float size_x = abs(wm.size.x) / 2.0f;
    float size_y = abs(wm.size.y) / 2.0f;

    b.top = center.y + size_y;
    b.bottom = center.y - size_y;
    b.left = center.x - size_x;
    b.right = center.x + size_x;

    /*logger.info(format("%f", center.x + size_x));*/
    /*logger.info(format("Recalculated box to: (top)%f (down)%f (left)%f (right)%f", b.top, b.bottom, b.left, b.right));*/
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
        bool contained = collision_BoxRegion(b, w);
        /*if (contains == true) {
            logger.info(format("region %u overlap detected", w.region_id)); 
        }*/
        auto w_loc = find(b.regions.begin(), b.regions.end(), w.region_id);
        bool included = contains(b.regions, w.region_id);

        if (contained && !included) {
            w.contained.push_back(e);
            b.regions.push_back(w.region_id);
            logger.info(
                format("Entity %d entered region %d", e.id(), w.region_id));
        } else if (!contained && included) {
            w.contained.erase(find_if(w.contained.begin(), w.contained.end(), same_entity));
            b.regions.erase(w_loc);
            logger.info(
                format("Entity %d exited region = %d ", e.id(), w.region_id));
        }
    }

    // for debugging
    // remove later

    /*td::stringstream str;
    str << "Entity " << e.id() << " is in regions: ";
    for (unsigned int reg_id : b.regions) {
        str << reg_id << " ";
    }
    logger.info(str.str());*/
}

void PhysSystem::setup_box(Entity& e, WorldObject& wm) {
    BoundingBox& b = registry.bounding_boxes.emplace(e);
    recalculate_bbox(wm, b);
    update_region(e, b);

    logger.info(format("bounding box created with t=%f b=%f l=%f r=%f", b.top, b.bottom, b.left, b.right));
}

void PhysSystem::step(float dt) {
    auto& movings = registry.movings;

    for (Entity& e : movings.entities) {
        Movement& m = registry.movings.get(e);
        // assumption: every moving item has a position
        WorldObject& wm = registry.world_objects.get(e);

        /*logger.info(format("Moving entity %d @ pos=(%f, %f)", e.id(),
                           wm.position.x,
                           wm.position.y));*/
        move(wm, m, dt, e);

        // legacy code
        Motion& motion = registry.motions.get(e);
        motion.position = wm.position;
        motion.scale = vec2(wm.size.x / 38.0f, wm.size.y / 43.0);

        /*logger.info(format("Moving entity %d to pos=(%f, %f)", e.id(),
                           wm.position.x, wm.position.y));*/

        if (registry.bounding_boxes.has(e)) {
            BoundingBox& box = registry.bounding_boxes.get(e);

            /*logger.info(format(
                "Entity %d detected to have bounding box, recalculating",
                e.id()));*/

            recalculate_bbox(wm, box);

            /*logger.info(format("Recalculated bounding box for entity %d ",
                               e.id()));

            logger.info(
                format("Updating region(s) for entity %d", e.id()));*/
            update_region(e, box);
            /*logger.info(
                format("Updated region(s) for entity %d", e.id()));*/
        }
    }

}
