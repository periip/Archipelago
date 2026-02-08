#include "collision_resolve_system.hpp"

#include "core/ecs/registry.hpp"
#include "systems/phys_system.hpp"
#include "systems/collision_system.hpp"

float vector_magnitude(vec2 vec) {
    return sqrt(vec.x * vec.x + vec.y * vec.y);
}

void CollisionResolveSystem::initialize(int a_priority) {
    logger = Logger("Collision Resolve System");

    GameSystem::initialize(a_priority);
}



// THIS ASSUMES THE TWO OBJECTS AREN'T COMPLETELY INSIDE EACHOTHER
// slightly expensive as we *do* need the actual distance of this depth
vec2 CollisionResolveSystem::deepest_corner(BoundingBox& b, BoundingBox& b_other, WorldObject& wm, WorldObject& wm_other) {
    vec2 corners[4] = {vec2(b.right, b.top), vec2(b.left, b.top),
                       vec2(b.right, b.bottom), vec2(b.left, b.bottom)};

    AABBCorner other_corners[4] = {
        {vec2(b_other.right, b_other.top), vec2(b_other.left, b_other.bottom)},
        {vec2(b_other.left, b_other.bottom), vec2(b_other.right, b_other.top)},
        {vec2(b_other.right, b_other.bottom), vec2(b_other.left, b_other.top)},
        {vec2(b_other.left, b_other.top), vec2(b_other.right, b_other.bottom)}};

    float max_dist = 1000000.f;
    float closest_dist = max_dist;
    vec2 closest_corner = vec2(0, 0);

    logger.info(
        format("the object is at @%f, %f", wm_other.position.x, wm_other.position.y));
    for (vec2 corner : corners) {
        /*logger.info(format("the corner is at @%f,%f", corner.x, corner.y));*/
        vec2 difference = corner - wm_other.position;
        float corner_dist = glm::length(difference);
        if (corner_dist < closest_dist) {
            closest_dist = corner_dist;
            closest_corner = corner;
        }
    }

    logger.info(format("close corner on this box determined to be @%f, %f", closest_corner.x, closest_corner.y));

    float closest_dist_other = max_dist;
    vec2 close_corner_other;
    vec2 far_corner;
    float tiebreaker_dist = 0;  // pick fartherst corner in cases of tie to maximize area

    for (AABBCorner corner : other_corners) {
        /*logger.info(format("the other box corner has position @%f, %f, with far corner @ %f, %f", corner.pos.x, corner.pos.y, corner.furthest_corner.x, corner.furthest_corner.y ));*/
        vec2 diff = wm.position - corner.pos;
        float diff_dist = glm::length(diff);
        logger.info(
            format("corner distance between x=%f y=%f and x=%f y=%f determined "
                   "to be %f",
                   corner.pos.x, corner.pos.y, closest_corner.x,
                   closest_corner.y, diff_dist));
        if (closest_dist_other - diff_dist > 0.1) {
            close_corner_other = corner.pos;
            far_corner = corner.furthest_corner;
            closest_dist_other = diff_dist;
        } else if (closest_dist_other - diff_dist < 0.1 && closest_dist_other - diff_dist > 0) {
            vec2 diff_tie = closest_corner - corner.pos;
            float diff_tie_dist = glm::length(diff);
            if (tiebreaker_dist < diff_tie_dist) {
                tiebreaker_dist = diff_tie_dist;
                closest_dist_other = diff_dist;
                far_corner = corner.furthest_corner;
                close_corner_other = corner.pos;
            }
        }
    }

    logger.info(format("closest corner determined on other box to be @%f, %f", close_corner_other.x, close_corner_other.y));


    vec2 intersect_point = vec2(0, 0);

    float intersect_area_x = abs(closest_corner.x - close_corner_other.x);
    float intersect_area_y = abs(closest_corner.y - close_corner_other.y);

    logger.info(format("sidelength x of intersection area: @%f", intersect_area_x));
    logger.info(
        format("sidelength y of intersection area: @%f", intersect_area_y));


    if (intersect_area_x > intersect_area_y) {
        intersect_point.y = closest_corner.y;
        float slope = (far_corner.x - close_corner_other.x) /
                      (far_corner.y - close_corner_other.y);
        intersect_point.x = close_corner_other.x + slope * intersect_area_y;
    } else {
        intersect_point.x = closest_corner.x;
        float slope = (far_corner.y - close_corner_other.y) /
                      (far_corner.x - close_corner_other.x);
        intersect_point.y = close_corner_other.y + slope * intersect_area_x;
    }


    /*float far_length_dist = glm::length(far_length);
    float dot = glm::dot(close_length, far_length);

    vec2 projected_closest = dot * far_length / (far_length_dist * far_length_dist);*/

    vec2 depth_vector = intersect_point - close_corner_other;

    return depth_vector;
}

void CollisionResolveSystem::new_displaced(Entity& e, Entity& o) {
    BoundingBox& b_e = registry.bounding_boxes.get(e);
    WorldObject& wm_e = registry.world_objects.get(e);
    BoundingBox& b_o = registry.bounding_boxes.get(o);
    WorldObject& wm_o = registry.world_objects.get(o);

    bool still_valid = collision_BoxBox(b_e, b_o);

    if (still_valid) {
        vec2 deepest = deepest_corner(b_e, b_o, wm_e, wm_o);

        logger.info(format("calculated deepest to be %f, %f", deepest.x, deepest.y));

        vec2 diff_vec = vec2(wm_e.position.x - wm_o.position.x,
                             wm_e.position.y - wm_o.position.y);
        vec2 return_vec = glm::normalize(diff_vec);

        if (registry.movings.has(e)) {
            Movement& moving = registry.movings.get(e);
            if (!(glm::length(moving.velocity) < 0.01)) {
                return_vec = glm::normalize(moving.velocity);
            }
        }

        /*vec2 diff_vec = vec2(wm_e.position.x - wm_o.position.x,
                             wm_e.position.y - wm_o.position.y);
        return_vec = glm::normalize(diff_vec);*/

        logger.info(format("return vector is %f, %f", return_vec.x, return_vec.y));

        float dot = glm::dot(deepest, return_vec);

        logger.info(format("dot returned %f", dot));

        vec2 displace_vector = return_vec * dot;

        float mass_sum = max(wm_e.mass + wm_o.mass, 1.f);
        float d_factor_e = wm_e.mass / mass_sum;
        float d_factor_o = wm_o.mass / mass_sum;

        vec2 displace_e = displace_vector * d_factor_e * -1.f;
        vec2 displace_o = displace_vector * d_factor_o;

        wm_e.position += displace_e;
        wm_o.position += displace_o;

        logger.info("updating box");

        PhysSystem::get_instance()->recalculate_bbox(wm_e, b_e);
        PhysSystem::get_instance()->recalculate_bbox(wm_o, b_o);

        if (registry.movings.has(e)) {
            registry.movings.get(e).velocity *= 0;
        }
        if (registry.movings.has(o)) {
            registry.movings.get(o).velocity *= 0;
        }

        logger.info(format("displaced entitys %u and %u to @%f, %f and @%f, %f", e.id(), o.id(), wm_e.position.x, wm_e.position.y, wm_o.position.x, wm_o.position.y));
    } else {
        logger.info(format("Collision between entity %u and %u no longer valid",
                           e.id(), o.id()));
    }
}

// FOR NOW: this only returns the closest collision pair of each collision
// as we ignore every collision further away or equal distance
std::vector<CollisionDepth> CollisionResolveSystem::get_sorted_depths() {
    std::vector<CollisionDepth> c_depths = {};


    for (Entity& e : registry.collisions.entities) {

        logger.info("reading collisions for entity");

        Collision& c = registry.collisions.get(e);
        logger.info(format("Collision has %d collisions for entity %d", c.collided_with.size(), e.id()));

        std::vector<float> e_depths = {};
        for (auto i = c.collided_with.begin(); i != c.collided_with.end();
             ++i) {
            logger.info("detected a collision spot");
            e_depths.push_back(i->first);
        }

        if (e_depths.size() > 0) {
            sort(e_depths.begin(), e_depths.end());
            float e_closest = e_depths.front();

            CollisionDepth c_depth = CollisionDepth{e_closest, e};

            c_depths.push_back(c_depth);

            logger.info(format("detected closest collision @f", e_closest));
        }
    }

    return c_depths;
}

void CollisionResolveSystem::step(float dt) {
    
    // logger.info("Finding closest collisions");

    std::vector<CollisionDepth> closest_collided = get_sorted_depths();
   
    /*logger.info(
        format("deetected %d collisions to look at", closest_collided.size()));*/

    for (CollisionDepth& c_d : closest_collided) {
        Entity& e_this = c_d.ent;
        Collision& c = registry.collisions.get(e_this);
        Entity e_other = c.collided_with[c_d.depth];
        
        logger.info(format("Initiate collision resolution for entity %u and %u", e_this.id(), e_other.id()));
        
        new_displaced(e_this, e_other);
    }

    registry.collisions.clear();
}


