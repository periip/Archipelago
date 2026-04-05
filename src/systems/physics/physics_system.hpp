#pragma once

#include "core/ecs/components.hpp"
#include "core/spatial_hash.hpp"
#include "glm/fwd.hpp"
#include "systems/game_system.hpp"

// A simple physics system that moves rigid bodies and checks for collision
class PhysicsSystem : public GameSystem<PhysicsSystem> {
    friend class Singleton<PhysicsSystem>;

    int priority = 0;
    float timer = 0.f;
    float interval = 0.f;

    std::unordered_map<std::string, TriangleMesh> collision_meshes;
    SpatialHash collision_spatial_hash{16.f};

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
    bool check_collisions(Entity entity, const Transform& transform, CollisionType col_type = CollisionType::MOVEMENT,
                          bool is_intrusive = true);

    // projects all points of a and b to a line
    // and then returns whther or not any overlap
    static bool project_to_line(const std::array<vec2, 3>& points_a, const std::array<vec2, 3>& points_b, vec2 line);

    // returns true if there cannot be a line drawn between two given point clouds
    // please make sure points are ordered such that every point is neighbored to the point before and after it in the
    // list (and that first and last points are neighbors)
    static bool separate_axis_theorem_check(const std::array<vec2, 3>& points_a, const std::array<vec2, 3>& points_b);

    // variant for box-trig collisions
    static bool check_collisions_trig(const TriangleMesh& t, const AABB& b);

    // variant for trig-trig collisions
    static bool check_collisions_trig(const TriangleMesh& t_1, const TriangleMesh& t_2);

    /**
     * Checks if the two passed AABBs collide with each other
     */
    static bool collides(const AABB& a, const AABB& b);

    /**
     * @param aabb the entities relative aabb
     * @param model_matrix the model matrix of the entity
     * @return the absolute world position of the aabb relative to the entities
     * position
     */
    static AABB get_world_aabb(AABB aabb, const mat3& model_matrix);
    static TriangleMesh get_world_mesh(const TriangleMesh& tm, const mat3& model_matrix);
    static void get_world_mesh(TriangleMesh& tm, const mat3& model_matrix);

    void init_coll_meshes();

    TriangleMesh get_new_coll_mesh(const std::string& mesh_name, const Texture& t, const vec2 offset = vec2(0.f, 0.f));

    static AABB generate_aabb_from_mesh(const TriangleMesh& tm);
    static void translate_local_points(TriangleMesh& tm, const vec2 translate);

    static void scale_local_points(TriangleMesh& tm, const vec2 scale);

    void recalculate_spatial_hash();
    void upsert_entity_in_spatial_hash(const Entity& entity, const vec2 position, const AABB& world_aabb);
    void upsert_entity_in_spatial_hash(const Entity& entity, const vec2 position, const vec2 scale, const AABB& aabb);
};
