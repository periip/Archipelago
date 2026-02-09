#include "collision_resolve_system.hpp"

#include "core/ecs/registry.hpp"
#include "systems/phys_system.hpp"
#include "systems/collision_system.hpp"

float vector_magnitude(vec2 vec) {
    return sqrt(vec.x * vec.x + vec.y * vec.y);
}

// Credits to my sister for putting up with me for 6+ hours in total
// to discuss on how to find the 'depth' of intersection of two boxes
// cause most websites are darn cowards and only use ball-box eamples
// also credits to
// https://research.ncl.ac.uk/game/mastersdegree/gametechnologies/physicstutorials/4collisiondetection/Physics%20-%20Collision%20Detection.pdf
// (resource given by a masters course from newcastle university) for some of
// the ideas on how to approach this problem and the idea of finding the contact
// normal via the 'axis of least intersection' which is majorly important i'm
// not sure if i could get this far without either of these (groups of) people

void CollisionResolveSystem::initialize(int a_priority, float tiebreak) {
    logger = Logger("Collision Resolve System", LoggerCategory::System);

    tiebreaker_threshold = tiebreak;

    GameSystem::initialize(a_priority);
}

std::vector<vec2> CollisionResolveSystem::get_corners(BoundingBox& b) {
    return {vec2(b.right, b.top), vec2(b.left, b.top), vec2(b.right, b.bottom),
            vec2(b.left, b.bottom)};
}

std::vector<vec2> CollisionResolveSystem::get_opposite_corners(BoundingBox& b) {
    return {vec2(b.left, b.bottom), vec2(b.right, b.bottom),
            vec2(b.left, b.top), vec2(b.right, b.top)};
}

int CollisionResolveSystem::index_of_closest_corner(std::vector<vec2> corners,
                                                    WorldObject& wm) {
    logger.info(
        format("the object is at @%f, %f", wm.position.x, wm.position.y));

    int best_index = 0;

    float max_dist = FLT_MAX;
    float closest_dist = max_dist;

    // finds the corner that is closest to the center of the other box
    for (int i = 0; i < corners.size(); i++) {
        vec2 corner = corners.at(i);
        vec2 difference = corner - wm.position;
        float corner_dist = glm::length(difference);

        // corner is closer than our previous best
        if (corner_dist < closest_dist) {
            closest_dist = corner_dist;
            best_index = i;
        }
    }

    return best_index;
}

int CollisionResolveSystem::index_of_closest_corner_tiebreak(
    std::vector<vec2> corners, WorldObject& wm, vec2 tiebreak_corner) {

    logger.info(format("the object is at @%f, %f", wm.position.x,
                       wm.position.y));

    int best_index = 0;

    float max_dist = FLT_MAX;
    float closest_dist = max_dist;
    float tiebreaker_dist = 0;

    // finds the corner that is closest to the other box, *and* is farhtest away from a current point we have
    for (int i = 0; i < corners.size(); i++) {
        vec2 corner = corners.at(i);
        vec2 difference = wm.position - corner;
        float corner_dist = glm::length(difference);

        logger.info(format("%f", closest_dist - corner_dist));

        // corner is closer than our previous best
        if (closest_dist - corner_dist > tiebreaker_threshold) {
            best_index = i;
            closest_dist = corner_dist;

        // corner is very close in distance to our previous best, so we want to check if it's also
            // further away from our tiebreaker spot than the previous best
        } else if ((closest_dist - corner_dist <
                   tiebreaker_threshold) && (closest_dist - corner_dist >= 0)) {

            logger.info("checking tiebreaker");

            // corner is further away than our previous best from tiebreaker
            vec2 diff_tiebreaker = tiebreak_corner - corner;
            float tiebreaker_corner_dist = glm::length(diff_tiebreaker);
            if (tiebreaker_corner_dist > tiebreaker_dist) {
                logger.info("tiebreaker update");

                tiebreaker_dist = tiebreaker_corner_dist;
                closest_dist = corner_dist;
                best_index = i;
            }
        } else {
            logger.info("Corner is too far away, or something has gone wrong with detecting alt-case");
        }
    }

    return best_index;
}

vec4 CollisionResolveSystem::get_intersection_point(vec2 close_corner,
                                                    vec2 close_corner_other,
                                                    vec2 far_corner) {
    vec2 intersect_point = vec2(0, 0);
    vec2 contact_normal = vec2(0, 0);

    float intersect_area_x = abs(close_corner.x - close_corner_other.x);
    float intersect_area_y = abs(close_corner.y - close_corner_other.y);

    logger.info(
        format("sidelength x of intersection area: @%f", intersect_area_x));
    logger.info(
        format("sidelength y of intersection area: @%f", intersect_area_y));

    if (intersect_area_x > intersect_area_y) {
        intersect_point.y = close_corner.y;
        float slope = (far_corner.x - close_corner_other.x) /
                      (far_corner.y - close_corner_other.y);
        intersect_point.x = close_corner_other.x + slope * intersect_area_y;
        contact_normal = glm::normalize(vec2(0, intersect_area_y));
    } else {
        intersect_point.x = close_corner.x;
        float slope = (far_corner.y - close_corner_other.y) /
                      (far_corner.x - close_corner_other.x);
        intersect_point.y = close_corner_other.y + slope * intersect_area_x;
        contact_normal = glm::normalize(vec2(intersect_area_x, 0));
    }

    return vec4(intersect_point, contact_normal);
}

vec2 CollisionResolveSystem::get_angle_of_return(Entity& e, WorldObject& wm_e,
                                                 WorldObject& wm_o) {
    vec2 diff_vec = vec2(wm_e.position.x - wm_o.position.x,
                         wm_e.position.y - wm_o.position.y);
    vec2 return_vec = glm::normalize(diff_vec);
    
    if (registry.movings.has(e)) {
        Movement& moving = registry.movings.get(e);
        if (!(glm::length(moving.velocity) < 0.01)) {
            return_vec = glm::normalize(moving.velocity);
        }
    }

    return return_vec;
}

void CollisionResolveSystem::displace_objects(WorldObject& wm_e,
                                              WorldObject& wm_o, BoundingBox& b_e, BoundingBox& b_o,
                                              vec2 displace_vector) {
    float mass_sum = max(wm_e.mass + wm_o.mass, 1.f);
    float d_factor_e = wm_e.mass / mass_sum;
    float d_factor_o = wm_o.mass / mass_sum;

    vec2 displace_e = displace_vector * d_factor_e * -1.f;
    vec2 displace_o = displace_vector * d_factor_o;

    logger.info(format("current: %f, %f", wm_e.position.x, wm_e.position.y));
    logger.info(format("previous: %f, %f", wm_e.previous_position.x, wm_e.previous_position.y));

    vec2 diff_previous_e = wm_e.previous_position - wm_e.position;
    vec2 diff_previous_o = wm_o.previous_position - wm_o.position;

    /*if (glm::length(displace_e) < glm::length(diff_previous_e)) {
        wm_e.position += displace_e;
    } else {
        wm_e.position = wm_e.previous_position;
    }

    if (glm::length(displace_o) < glm::length(diff_previous_o)) {
        wm_o.position += displace_o;
    } else {
        wm_o.position = wm_o.previous_position;
    }*/

    wm_e.position += displace_e;
    wm_o.position += displace_o;

    /*if (wm_e.mass != 0) {
        wm_e.position = wm_e.previous->position;
    }

    if (wm_o.mass != 0) {
        wm_o.position = wm_o.previous->position;
    }*/

    PhysSystem::get_instance()->recalculate_bbox(wm_e, b_e);
    PhysSystem::get_instance()->recalculate_bbox(wm_o, b_o);
}

// wms unused for now, but future can define "bounce factor" on velocity retain
void CollisionResolveSystem::update_velocities(Entity& e, Entity& o,
                                               WorldObject& wm_e,
                                               WorldObject& wm_o) {
    if (registry.movings.has(e)) {
        registry.movings.get(e).velocity *= 0.95;
    }
    if (registry.movings.has(o)) {
        registry.movings.get(o).velocity *= 0.95;
    }
}



// THIS ASSUMES THE TWO OBJECTS AREN'T COMPLETELY INSIDE EACHOTHER
// slightly expensive as we *do* need the actual distance of this depth
vec4 CollisionResolveSystem::deepest_corner(BoundingBox& b, BoundingBox& b_other, WorldObject& wm, WorldObject& wm_other) {
    std::vector<vec2> corners = get_corners(b);

    std::vector<vec2> corners_other = get_corners(b_other);
    std::vector<vec2> far_corners = get_opposite_corners(b_other);

    int near_closest_index = index_of_closest_corner(corners, wm_other);
    vec2 closest_corner = corners.at(near_closest_index);

    logger.info(format("close corner on this box determined to be @%f, %f", closest_corner.x, closest_corner.y));

    int other_closest_index =
        index_of_closest_corner_tiebreak(corners_other, wm, closest_corner);
    vec2 closest_corner_other = corners_other.at(other_closest_index);
    vec2 far_corner = far_corners.at(other_closest_index);

    logger.info(format("closest corner determined on other box to be @%f, %f",
                       closest_corner_other.x, closest_corner_other.y));

    logger.info(format("far corner found to be @ x=%f, y=%f", far_corner.x, far_corner.y));

    vec4 collision_vec = get_intersection_point(
        closest_corner, closest_corner_other, far_corner);

    logger.info(format("intersection point found at x=%f, y=%f",
                       collision_vec.x, collision_vec.y));

    vec4 depth_vector =
        vec4(vec2(collision_vec.x, collision_vec.y) - closest_corner_other,
                             collision_vec.z, collision_vec.w);

    logger.info(format("depth vector of intersection determined to be x=%f, y=%f", depth_vector.x, depth_vector.y));

    return depth_vector;
}

void CollisionResolveSystem::new_displaced(Entity& e, Entity& o) {

    logger.info(format("------------------entity this is %u", e.id()));

    // pair no longer valid
    if (!registry.bounding_boxes.has(e) || !registry.bounding_boxes.has(o)) {
        return;
    }

    BoundingBox& b_e = registry.bounding_boxes.get(e);
    WorldObject& wm_e = registry.world_objects.get(e);
    BoundingBox& b_o = registry.bounding_boxes.get(o);
    WorldObject& wm_o = registry.world_objects.get(o);

    bool still_valid = collision_BoxBox(b_e, b_o);

    if (still_valid) {
        vec4 deepest = deepest_corner(b_e, b_o, wm_e, wm_o);

        logger.info(format("calculated deepest to be %f, %f", deepest.x, deepest.y));

        vec2 return_vec = vec2(deepest.z, deepest.w);
        /*vec2 return_vec = get_angle_of_return(e, wm_e, wm_o);*/

        logger.info(format("return vector is %f, %f", return_vec.x, return_vec.y));

        float dot = glm::dot(vec2(deepest.x, deepest.y), return_vec);

        logger.info(format("dot returned %f", dot));

        vec2 displace_vector = return_vec * dot;

        displace_objects(wm_e, wm_o, b_e, b_o, displace_vector);

        update_velocities(e, o, wm_e, wm_o);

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
        
        if (registry.collisions.has(e_this)) {
            Collision& c = registry.collisions.get(e_this);
            Entity e_other = c.collided_with[c_d.depth];

            logger.info(
                format("Initiate collision resolution for entity %u and %u",
                       e_this.id(), e_other.id()));

            new_displaced(e_this, e_other);
        } else {
            logger.info(
                "Entity was removed or lost collision somewhere, skipping");
        }
    }

    registry.collisions.clear();
}


