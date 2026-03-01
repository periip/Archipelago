#include <algorithm>
#include <set>

#include "core/ecs/registry.hpp"
#include "physics_system.hpp"
#include "render/utilities.hpp"

AABB PhysicsSystem::get_world_aabb(AABB aabb, const vec2& position) {
    aabb.top_left += position;
    aabb.top_right += position;
    aabb.bottom_left += position;
    aabb.bottom_right += position;
    return aabb;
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

bool PhysicsSystem::separate_axis_theorem_check(std::vector<vec2> points_a, std::vector<vec2> points_b) {
    for (int i = 0; i < points_a.size(); i++) {
        const vec2 p_current = points_a.at(i);
        vec2 p_next = points_a.at(i);

        if (i == points_a.size() - 1) {
            p_next = points_a.at(0);
        } else {
            p_next = points_a.at(i + 1);
        }

        const vec2 norm = glm::normalize(vec2(p_next.x - p_current.x, p_current.y - p_next.y));

        if (!project_to_line(points_a, points_b, norm)) {
            return false;
        }
    }

    for (int i = 0; i < points_b.size(); i++) {
        const vec2 p_current = points_b.at(i);
        vec2 p_next = points_b.at(i);

        if (i == points_b.size() - 1) {
            p_next = points_b.at(0);
        } else {
            p_next = points_b.at(i + 1);
        }

        const vec2 norm = glm::normalize(vec2(p_next.x - p_current.x, p_current.y - p_next.y));

        if (!project_to_line(points_a, points_b, norm)) {
            return false;
        }
    }

    return true;
}

bool PhysicsSystem::check_collisions_trig(TriangleMesh& t, AABB& b) {
    const std::vector<vec2> points_b = {b.top_left, b.top_right, b.bottom_right, b.bottom_left};

    for (Triangle& trig : t.trigs) {
        const std::vector<vec2> points_a = {trig.points.at(0).world_pos, trig.points.at(1).world_pos,
                                            trig.points.at(2).world_pos};
        if (separate_axis_theorem_check(points_a, points_b) == true) {
            return true;
        }
    }

    return false;
}

bool PhysicsSystem::check_collisions_trig(TriangleMesh& t_1, TriangleMesh& t_2) {
    std::vector<std::vector<vec2>> mesh_points_a = {};
    std::vector<std::vector<vec2>> mesh_points_b = {};

    for (Triangle& trig_a : t_1.trigs) {
        const std::vector<vec2> points_a = {trig_a.points.at(0).world_pos, trig_a.points.at(1).world_pos,
                                            trig_a.points.at(2).world_pos};
        mesh_points_a.push_back(points_a);
    }

    for (Triangle& trig_b : t_2.trigs) {
        const std::vector<vec2> points_b = {trig_b.points.at(0).world_pos, trig_b.points.at(1).world_pos,
                                            trig_b.points.at(2).world_pos};
        mesh_points_b.push_back(points_b);
    }

    for (const std::vector<vec2>& trigpoints_a : mesh_points_a) {
        for (const std::vector<vec2>& trigpoints_b : mesh_points_b) {
            if (separate_axis_theorem_check(trigpoints_a, trigpoints_b) == true) {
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

bool PhysicsSystem::check_collisions(const Entity& entity, const Transform& transform, CollisionType col_type) {
    // AABB aabb = registry.aabbs.get(entity);
    // aabb = get_world_aabb(aabb, transform.position);

    Collider& e_col = registry.colliders.get(entity);
    AABB aabb = get_world_aabb(e_col.box, transform.position);

    TriangleMesh e_tm =
        (e_col.mesh_bounds.find(col_type) != e_col.mesh_bounds.end()) ? e_col.mesh_bounds[col_type] : TriangleMesh{};
    const bool e_has_tm = (e_tm.trigs.size() > 0);

    if (e_has_tm) {
        update_mesh(e_tm, transform);
        e_col.mesh_bounds[col_type] = e_tm;
    }

    bool did_collide = false;
    registry.colliders.for_each([&](const Entity& other, Collider& o_col) {
        if (other.id() == entity.id()) {
            return;
        }

        if (!registry.transforms.has(other)) {
            return;
        }

        const Transform& trans_other = registry.transforms.get(other);
        const AABB other_aabb = PhysicsSystem::get_world_aabb(o_col.box, trans_other.position);
        TriangleMesh o_tm = (o_col.mesh_bounds.find(col_type) != o_col.mesh_bounds.end()) ? o_col.mesh_bounds[col_type]
                                                                                          : TriangleMesh{};
        const bool o_has_tm = {o_tm.trigs.size() > 0};

        if (o_has_tm) {
            update_mesh(o_tm, trans_other);
            o_col.mesh_bounds[col_type] = o_tm;
        }

        if (PhysicsSystem::collides(aabb, other_aabb)) {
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
                    if (mover.id() == entity.id() && coll.other.id() == other.id()) {
                        already_recorded = true;
                    }
                });

                if (!already_recorded) {
                    registry.collisions.emplace_with_duplicates(entity, other);

                    // If the other entity is not moving, it won't have its own collision check,
                    // so we record the collision from its perspective as well.
                    const bool other_will_move =
                        registry.motions.has(other) && glm::length2(registry.motions.get(other).velocity) > 1e-6;
                    if (!other_will_move) {
                        registry.collisions.emplace_with_duplicates(other, entity);
                    }
                }

                did_collide = true;
            }
        }
    });

    return did_collide;
}
