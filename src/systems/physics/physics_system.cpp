#include "physics_system.hpp"

#include <sstream>

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "systems/physics/load_mesh.hpp"
#include "systems/render_system.hpp"

constexpr float EPSILON = 1e-6;

void PhysicsSystem::init_coll_meshes() {
    Config config(config_path("physics.json"));
    auto json_array = config.get_optional<std::vector<std::string>>("meshNames");

    if (json_array.has_value()) {
        const std::vector<std::string>& mesh_names = json_array.value();

        for (const std::string& name : mesh_names) {
            const std::string file_path = mesh_path(name + ".obj");
            TriangleMesh tm = {};
            if (loadFromObjFile(file_path, tm)) {
                collision_meshes[name] = tm;
            } else {
                continue;
            }
        }
    }
}

void PhysicsSystem::translate_local_points(TriangleMesh& tm, const vec2 translate) {
    for (Triangle& t : tm.trigs) {
        for (MeshPoint& mp : t.points) {
            mp.local_pos += translate;
        }
    }
}

void PhysicsSystem::scale_local_points(TriangleMesh& tm, const vec2 scale) {
    for (Triangle& t : tm.trigs) {
        for (MeshPoint& mp : t.points) {
            mp.local_pos = vec2(mp.local_pos.x * scale.x, mp.local_pos.y * scale.y);
        }
    }
}

TriangleMesh PhysicsSystem::get_new_coll_mesh(const std::string& mesh_name, const Texture& t, const vec2 offset) {
    const float default_size_x = RenderSystem::get_instance()->get_default_size().x;
    const vec2 base_size = vec2(default_size_x, t.get_aspect_ratio() * default_size_x);

    TriangleMesh col_mesh = (collision_meshes[mesh_name]);
    scale_local_points(col_mesh, t.get_size() / base_size);
    translate_local_points(col_mesh, offset);
    return col_mesh;
}

AABB PhysicsSystem::generate_aabb_from_mesh(const TriangleMesh& tm, const vec2 scale) {
    float largest_y = -FLT_MAX;
    float largest_x = -FLT_MAX;
    float smallest_x = FLT_MAX;
    float smallest_y = FLT_MAX;

    for (const Triangle& t : tm.trigs) {
        for (const MeshPoint& mp : t.points) {
            if (mp.local_pos.y < smallest_y) {
                smallest_y = mp.local_pos.y;
            }
            if (mp.local_pos.y > largest_y) {
                largest_y = mp.local_pos.y;
            }
            if (mp.local_pos.x < smallest_x) {
                smallest_x = mp.local_pos.x;
            }
            if (mp.local_pos.x > largest_x) {
                largest_x = mp.local_pos.x;
            }
        }
    }

    logger.info("found bounds %f %f %f %f", smallest_x, largest_x, smallest_y, largest_y);

    const float sx_scaled = smallest_x * scale.x;
    const float sy_scaled = smallest_y * scale.y;
    const float lx_scaled = largest_x * scale.x;
    const float ly_scaled = largest_y * scale.y;

    return {vec2(sx_scaled, ly_scaled), vec2(lx_scaled, ly_scaled), vec2(sx_scaled, sy_scaled),
            vec2(lx_scaled, sy_scaled)};
}

void PhysicsSystem::update_aabb_from_mesh(const TriangleMesh& tm, const vec2 scale, AABB& b) {
    const AABB temp_b = generate_aabb_from_mesh(tm, scale);
    b.top_left = temp_b.top_left;
    b.top_right = temp_b.top_right;
    b.bottom_left = temp_b.bottom_left;
    b.bottom_right = temp_b.bottom_right;
}

void PhysicsSystem::initialize(const int a_priority) {
    init_coll_meshes();
    logger.info("Created %u meshes", collision_meshes.size());
    GameSystem::initialize(a_priority);
}

void PhysicsSystem::relocate_mesh_point(MeshPoint& mp, vec2 scale, vec2 origin) {
    mp.world_pos = origin + vec2(mp.local_pos.x * scale.x, mp.local_pos.y * scale.y);
}

void PhysicsSystem::update_mesh(TriangleMesh& tm, const Transform& t) {
    for (Triangle& trig : tm.trigs) {
        for (MeshPoint& mp : trig.points) {
            relocate_mesh_point(mp, t.scale, t.position);
        }
    }
}

void PhysicsSystem::step(const float dt) {
    const float step_seconds = dt / 1000.f;

    // Clear collisions from the last step
    registry.collisions.clear();

    registry.motions.for_each([&](const Entity& entity, Motion& motion) {
        // TODO(peyton): Decouple position and velocity
        if (glm::length2(motion.velocity) <= EPSILON) {
            return;
        }

        // Assume can only collide with textured entities since we need their
        // size, if we add invisible barriers later this may change (or we can
        // just use invisible textures)
        if (!registry.sprites.has(entity)) {
            return;
        }

        if (!registry.transforms.has(entity)) {
            logger.error("Entity %d has motion but no transform, skipping physics for this entity", entity.id());
            return;
        }

        auto& transform = registry.transforms.get(entity);

        // TODO(Alex): if anchoring is used in normal objects, we might need to add it to ensure the location of the
        // hitbox is correct
        const vec2& hitbox_size = registry.sprites.get(entity).texture.get_size();
        const bool has_aabb = registry.aabbs.has(entity);

        const float dx = motion.velocity.x * step_seconds;
        transform.position.x += dx;
        if (!Map::get_instance()->is_walkable(hitbox_size, transform.position)) {
            transform.position.x -= dx;
        } else if (has_aabb && check_collisions(entity, transform)) {
            if (registry.aabbs.get(entity).block_movement) {
                transform.position.x -= dx;
            }
        }

        const float dy = motion.velocity.y * step_seconds;
        transform.position.y += dy;
        if (!Map::get_instance()->is_walkable(hitbox_size, transform.position)) {
            transform.position.y -= dy;
        } else if (has_aabb && check_collisions(entity, transform)) {
            if (registry.aabbs.get(entity).block_movement) {
                transform.position.y -= dy;
            }
        }
    });
}

std::string PhysicsSystem::get_system_name() {
    return "PhysicsSystem";
}
