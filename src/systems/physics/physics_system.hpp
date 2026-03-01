#pragma once

#include "core/ecs/components.hpp"
#include "systems/game_system.hpp"

// A simple physics system that moves rigid bodies and checks for collision
class PhysicsSystem : public GameSystem<PhysicsSystem> {
    int priority;
    float timer;
    float interval;

    std::unordered_map<std::string, TriangleMesh> collision_meshes;

public:
    /**
     * @brief Initialize the Physics System
     *
     * @param a_priority The priority of the system. The higher the priority the
     * sooner it gets executed first.

     */
    void initialize(int a_priority) override;
    /**
     * @brief Simulates physics on all physics based entities in the world.
     *
     * @param dt
     */
    void step(float dt) override;
    std::string get_system_name() override;

    /**
     * Checks collisions of an entity against all other entities
     * @param entity The entity to check
     * @param position Its position from its motion component
     * @return true if it collides with any entity, false otherwise
     */
    static bool check_collisions(const Entity& entity, const Transform& transform,
                                 CollisionType col_type = CollisionType::MOVEMENT);

    // projects all points of a and b to a line
    // and then returns whther or not any overlap
    static bool project_to_line(const std::vector<vec2>& points_a, const std::vector<vec2>& points_b, vec2 line);

    // returns true if there cannot be a line drawn between two given point clouds
    // please make sure points are ordered such that every point is neighbored to the point before and after it in the
    // list (and that first and last points are neighbors)
    static bool separate_axis_theorem_check(std::vector<vec2> points_a, std::vector<vec2> points_b);

    // variant for box-trig collisions
    static bool check_collisions_trig(TriangleMesh& t, AABB& b);

    // variant for trig-trig collisions
    static bool check_collisions_trig(TriangleMesh& t_1, TriangleMesh& t_2);

    /**
     * Checks if the two passed AABBs collide with each other
     */
    static bool collides(const AABB& a, const AABB& b);

    /**
     * @param aabb the entities relative aabb
     * @param position the position of the entity to offset
     * @return the absolute world position of the aabb relative to the entities
     * position
     */
    static AABB get_world_aabb(AABB aabb, const vec2& position);

    // updates a meshpoint's location based on scale and origin of shape
    // DOES NOT SUPPORT ROTATION
    static void relocate_mesh_point(MeshPoint& mp, vec2 scale, vec2 origin);

    // updates a mesh to be in sync with transform of entity
    // DOES NOT SUPPORT ROTATION
    static void update_mesh(TriangleMesh& tm, const Transform& t);

    void init_coll_meshes();

    TriangleMesh get_new_coll_mesh(const std::string& mesh_name, const Texture& t, const vec2 offset = vec2(0.f, 0.f));

    static AABB generate_aabb_from_mesh(const TriangleMesh& tm, const vec2 scale);

    static void update_aabb_from_mesh(const TriangleMesh& tm, const vec2 scale, AABB& b);

    static void translate_local_points(TriangleMesh& tm, const vec2 translate);

    static void scale_local_points(TriangleMesh& tm, const vec2 scale);
};
