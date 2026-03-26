#include <cfloat>

#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "glm/fwd.hpp"
#include "physics_system.hpp"
#include "render/utilities.hpp"

constexpr float MINIMUM_COLLISION_DISTANCE_SQ = 64.f * 64.f;

AABB PhysicsSystem::get_world_aabb(AABB aabb, const mat3& model_matrix) {
    const mat4x3 box = {vec3(aabb.top_left, 1.f), vec3(aabb.top_right, 1.f), vec3(aabb.bottom_left, 1.f),
                        vec3(aabb.bottom_right, 1.f)};
    mat4x3 transformed_box = model_matrix * box;
    aabb.top_left = vec2(transformed_box[0]);
    aabb.top_right = vec2(transformed_box[1]);
    aabb.bottom_left = vec2(transformed_box[2]);
    aabb.bottom_right = vec2(transformed_box[3]);

    // We need to reorder the points so that top_left is actually the top left point, etc. This is because the AABB may
    // be rotated and the points may not be in the correct order.
    const float min_x = std::min({aabb.top_left.x, aabb.top_right.x, aabb.bottom_left.x, aabb.bottom_right.x});
    const float max_x = std::max({aabb.top_left.x, aabb.top_right.x, aabb.bottom_left.x, aabb.bottom_right.x});
    const float min_y = std::min({aabb.top_left.y, aabb.top_right.y, aabb.bottom_left.y, aabb.bottom_right.y});
    const float max_y = std::max({aabb.top_left.y, aabb.top_right.y, aabb.bottom_left.y, aabb.bottom_right.y});

    aabb.top_left = vec2(min_x, max_y);
    aabb.top_right = vec2(max_x, max_y);
    aabb.bottom_left = vec2(min_x, min_y);
    aabb.bottom_right = vec2(max_x, min_y);
    return aabb;
}

TriangleMesh PhysicsSystem::get_world_mesh(TriangleMesh tm, const mat3& model_matrix) {
    for (Triangle& t : tm.trigs) {
        for (vec2& mp : t.points) {
            mp = vec2(model_matrix * vec3(mp, 1.f));
        }
    }
    return tm;
}

// inspired by https://stackoverflow.com/questions/4375876/separating-axis-theorem-is-driving-me-nuts
// https://stackoverflow.com/questions/3269434/whats-the-most-efficient-way-to-test-if-two-ranges-overlap
// assumes line is a normalized vector for simpler calculations
bool PhysicsSystem::project_to_line(const std::vector<vec2>& points_a, const std::vector<vec2>& points_b, vec2 line) {
    float smallest_a = FLT_MAX;
    float largest_a = -FLT_MAX;
    float smallest_b = FLT_MAX;
    float largest_b = -FLT_MAX;

    for (const vec2 point : points_a) {
        const float line_pos = glm::dot(point, line);
        if (line_pos < smallest_a) {
            smallest_a = line_pos;
        }
        if (line_pos > largest_a) {
            largest_a = line_pos;
        }
    }

    for (const vec2 point : points_b) {
        const float line_pos = glm::dot(point, line);
        if (line_pos < smallest_b) {
            smallest_b = line_pos;
        }
        if (line_pos > largest_b) {
            largest_b = line_pos;
        }
    }

    return (smallest_a <= largest_b && smallest_b <= largest_a);
}

bool PhysicsSystem::separate_axis_theorem_check(const std::vector<vec2>& points_a, const std::vector<vec2>& points_b) {
    for (size_t i = 0; i < points_a.size(); i++) {
        const vec2 p_current = points_a.at(i);
        const vec2 p_next = points_a.at((i + 1) % points_a.size());

        const vec2 norm = glm::normalize(vec2(p_next.y - p_current.y, p_current.x - p_next.x));

        // Form the norm of the edge of triangle A
        if (!project_to_line(points_a, points_b, norm)) {
            return false;
        }
    }

    for (size_t i = 0; i < points_b.size(); i++) {
        const vec2 p_current = points_b.at(i);
        const vec2 p_next = points_b.at((i + 1) % points_b.size());

        const vec2 norm = glm::normalize(vec2(p_next.y - p_current.y, p_current.x - p_next.x));

        if (!project_to_line(points_a, points_b, norm)) {
            return false;
        }
    }

    return true;
}

bool PhysicsSystem::check_collisions_trig(TriangleMesh& t, AABB& b) {
    const std::vector<vec2> points_b = {b.top_left, b.top_right, b.bottom_left, b.bottom_right};

    for (Triangle& trig : t.trigs) {
        const std::vector<vec2> points_a = {trig.points.at(0), trig.points.at(1), trig.points.at(2)};
        if (separate_axis_theorem_check(points_a, points_b) == true) {
            return true;
        }
    }

    return false;
}

bool PhysicsSystem::check_collisions_trig(TriangleMesh& t_1, TriangleMesh& t_2) {
    for (const auto triangle_a : t_1.trigs) {
        const std::vector<vec2> points_a = {triangle_a.points.at(0), triangle_a.points.at(1), triangle_a.points.at(2)};
        for (const auto triangle_b : t_2.trigs) {
            const std::vector<vec2> points_b = {triangle_b.points.at(0), triangle_b.points.at(1),
                                                triangle_b.points.at(2)};
            if (separate_axis_theorem_check(points_a, points_b) == true) {
                return true;
            }
        }
    }

    return false;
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

bool PhysicsSystem::check_collisions(Entity entity, const Transform& transform, CollisionType col_type) {
    const mat3& model_matrix = to_optimized_model_matrix(transform);
    const vec2 self_position = model_matrix[2];

    Collider& e_col = registry.colliders.get(entity);
    AABB aabb = get_world_aabb(e_col.box, model_matrix);

    bool did_collide = false;

    std::vector<Entity> nearby_entities = spatial_hash.get_nearby_entities(self_position);
    for (Entity other : nearby_entities) {
        if (other.id() == entity.id()) {
            continue;
        }

        Collider& o_col = registry.colliders.get(other);
        // Skip entities that aren't nearby
        const mat3& model_matrix_other = to_optimized_model_matrix(registry.transforms.get(other));
        const vec2& other_pos = model_matrix_other[2];

        // const mat3& model_matrix_other = registry.model_matrices.get(other);
        // logger.debug("%f %f %f %f", o_col.box.top_left.x, o_col.box.top_left.y, o_col.box.bottom_right.x,
        //              o_col.box.bottom_right.y);
        const AABB other_aabb = PhysicsSystem::get_world_aabb(o_col.box, model_matrix_other);
        if (PhysicsSystem::collides(aabb, other_aabb)) {
            // logger.debug("%f %f %f %f", other_aabb.top_left.x, other_aabb.top_left.y, other_aabb.bottom_right.x,
            //              other_aabb.bottom_right.y);
            const bool e_has_tm = (e_col.mesh_bounds.find(col_type) != e_col.mesh_bounds.end());
            auto e_tm = (e_has_tm) ? e_col.mesh_bounds[col_type] : TriangleMesh{};

            const bool o_has_tm = o_col.mesh_bounds.find(col_type) != o_col.mesh_bounds.end();
            auto o_tm = (o_has_tm) ? o_col.mesh_bounds[col_type] : TriangleMesh{};

            if (o_has_tm) {
                o_tm = get_world_mesh(o_tm, model_matrix_other);
            }

            if (e_has_tm) {
                e_tm = get_world_mesh(e_tm, model_matrix);
            }

            bool collided = false;
            if (e_has_tm && o_has_tm) {
                collided = check_collisions_trig(e_tm, o_tm);
            } else if (e_has_tm || o_has_tm) {
                TriangleMesh& tm = (e_has_tm) ? e_tm : o_tm;
                AABB b = (!e_has_tm) ? aabb : other_aabb;

                collided = check_collisions_trig(tm, b);
            } else {
                collided = true;
            }

            if (collided) {
                // Check if we've already recorded this collision in this frame
                bool already_recorded = false;
                registry.collisions.for_each([&](const Entity& mover, const Collision& coll) {
                    if (mover.id() == entity.id() && coll.other.id() == other.id() && coll.type == col_type) {
                        already_recorded = true;
                    }
                });

                if (!already_recorded) {
                    registry.collisions.emplace_with_duplicates(entity, col_type, other);

                    // If the other entity is not moving, it won't have its own collision check,
                    // so we record the collision from its perspective as well.
                    const bool other_will_move =
                        registry.motions.has(other) && glm::length2(registry.motions.get(other).velocity) > 1e-6;
                    if (!other_will_move) {
                        registry.collisions.emplace_with_duplicates(other, col_type, entity);
                    }
                }

                did_collide = true;
            }
        }
    }

    // registry.colliders.for_each([&](const Entity& other, Collider& o_col) {
    //     if (other.id() == entity.id()) {
    //         return;
    //     }
    // if (!registry.transforms.has(other) || o_col.is_debug) {
    //     return;
    // }
    //     // Skip entities that aren't nearby
    //     const mat3& model_matrix_other = to_optimized_model_matrix(registry.transforms.get(other));
    //     const vec2& other_pos = model_matrix_other[2];
    //     if (glm::length2(other_pos - self_position) > MINIMUM_COLLISION_DISTANCE_SQ) {
    //         return;
    //     }

    //     // const mat3& model_matrix_other = registry.model_matrices.get(other);
    //     // logger.debug("%f %f %f %f", o_col.box.top_left.x, o_col.box.top_left.y, o_col.box.bottom_right.x,
    //     //              o_col.box.bottom_right.y);
    //     const AABB other_aabb = PhysicsSystem::get_world_aabb(o_col.box, model_matrix_other);
    //     if (PhysicsSystem::collides(aabb, other_aabb)) {
    //         // logger.debug("%f %f %f %f", other_aabb.top_left.x, other_aabb.top_left.y, other_aabb.bottom_right.x,
    //         //              other_aabb.bottom_right.y);
    //         const bool e_has_tm = (e_col.mesh_bounds.find(col_type) != e_col.mesh_bounds.end());
    //         auto e_tm = (e_has_tm) ? e_col.mesh_bounds[col_type] : TriangleMesh{};

    //         const bool o_has_tm = o_col.mesh_bounds.find(col_type) != o_col.mesh_bounds.end();
    //         auto o_tm = (o_has_tm) ? o_col.mesh_bounds[col_type] : TriangleMesh{};

    //         if (o_has_tm) {
    //             o_tm = get_world_mesh(o_tm, model_matrix_other);
    //         }

    //         if (e_has_tm) {
    //             e_tm = get_world_mesh(e_tm, model_matrix);
    //         }

    //         bool collided = false;
    //         if (e_has_tm && o_has_tm) {
    //             collided = check_collisions_trig(e_tm, o_tm);
    //         } else if (e_has_tm || o_has_tm) {
    //             TriangleMesh& tm = (e_has_tm) ? e_tm : o_tm;
    //             AABB b = (!e_has_tm) ? aabb : other_aabb;

    //             collided = check_collisions_trig(tm, b);
    //         } else {
    //             collided = true;
    //         }

    //         if (collided) {
    //             // Check if we've already recorded this collision in this frame
    //             bool already_recorded = false;
    //             registry.collisions.for_each([&](const Entity& mover, const Collision& coll) {
    //                 if (mover.id() == entity.id() && coll.other.id() == other.id() && coll.type == col_type) {
    //                     already_recorded = true;
    //                 }
    //             });

    //             if (!already_recorded) {
    //                 registry.collisions.emplace_with_duplicates(entity, col_type, other);

    //                 // If the other entity is not moving, it won't have its own collision check,
    //                 // so we record the collision from its perspective as well.
    //                 const bool other_will_move =
    //                     registry.motions.has(other) && glm::length2(registry.motions.get(other).velocity) > 1e-6;
    //                 if (!other_will_move) {
    //                     registry.collisions.emplace_with_duplicates(other, col_type, entity);
    //                 }
    //             }

    //             did_collide = true;
    //         }
    //     }
    // });

    return did_collide;
}
