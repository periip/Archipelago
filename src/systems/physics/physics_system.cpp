#include "physics_system.hpp"

#include "core/common.hpp"
#include "core/config.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/spatial_hash.hpp"
#include "core/utilities.hpp"
#include "render/utilities.hpp"
#include "systems/physics/load_mesh.hpp"
#include "systems/render_system.hpp"

constexpr float EPSILON = 1e-6;

void PhysicsSystem::init_coll_meshes() {
    const auto mesh_root_path = mesh_path("");
    const std::filesystem::path mesh_directory = mesh_root_path;

    for (const auto& entry : std::filesystem::recursive_directory_iterator(mesh_directory)) {
        if (std::filesystem::is_regular_file(entry) && entry.path().extension() == ".obj") {
            std::string mesh_name = trim_path_prefix(entry.path(), mesh_directory);
            auto extension_length = entry.path().extension().string().length();
            mesh_name = mesh_name.substr(0, mesh_name.length() - extension_length);
            loadFromObjFile(entry.path().string(), collision_meshes[mesh_name]);
            collision_meshes[mesh_name].box = generate_aabb_from_mesh(collision_meshes[mesh_name]);
        }
    }
}

void PhysicsSystem::translate_local_points(TriangleMesh& tm, const vec2 translate) {
    for (Triangle& t : tm.trigs) {
        for (vec2& mp : t.points) {
            mp += translate;
        }
    }
}

void PhysicsSystem::scale_local_points(TriangleMesh& tm, const vec2 scale) {
    for (Triangle& t : tm.trigs) {
        for (vec2& mp : t.points) {
            mp = vec2(mp.x * scale.x, mp.y * scale.y);
        }
    }
    tm.box.top_left *= scale;
    tm.box.bottom_right *= scale;
    tm.box.top_right *= scale;
    tm.box.bottom_left *= scale;
}

TriangleMesh PhysicsSystem::get_new_coll_mesh(const std::string& mesh_name, const Texture& t, const vec2 /*offset*/) {
    TriangleMesh col_mesh = collision_meshes[mesh_name];
    col_mesh.mesh_name = mesh_name;
    col_mesh.texture_path = t.get_path();
    scale_local_points(col_mesh, t.get_size());
    return col_mesh;
}

AABB PhysicsSystem::generate_aabb_from_mesh(const TriangleMesh& tm) {
    float largest_y = -FLT_MAX;
    float largest_x = -FLT_MAX;
    float smallest_x = FLT_MAX;
    float smallest_y = FLT_MAX;

    for (const Triangle& t : tm.trigs) {
        for (const vec2& mp : t.points) {
            if (mp.y < smallest_y) {
                smallest_y = mp.y;
            }
            if (mp.y > largest_y) {
                largest_y = mp.y;
            }
            if (mp.x < smallest_x) {
                smallest_x = mp.x;
            }
            if (mp.x > largest_x) {
                largest_x = mp.x;
            }
        }
    }

    const float sx_scaled = smallest_x;
    const float sy_scaled = smallest_y;
    const float lx_scaled = largest_x;
    const float ly_scaled = largest_y;

    return {vec2(sx_scaled, ly_scaled), vec2(lx_scaled, ly_scaled), vec2(sx_scaled, sy_scaled),
            vec2(lx_scaled, sy_scaled)};
}

void PhysicsSystem::upsert_entity_in_spatial_hash(const Entity& entity, const vec2 position, const AABB& aabb) {
    collision_spatial_hash.remove_aabb(entity);
    collision_spatial_hash.insert_aabb(position, aabb, entity);
}

void PhysicsSystem::upsert_entity_in_spatial_hash(const Entity& entity, const vec2 position, const vec2 scale,
                                                  const AABB& aabb) {
    collision_spatial_hash.remove_aabb(entity);
    collision_spatial_hash.insert_aabb(position, aabb, scale, TILE_SIZE, entity);
}

void PhysicsSystem::recalculate_spatial_hash() {
    collision_spatial_hash.clear();
    registry.colliders.for_each([&](const Entity& entity, Collider& col) {
        if (!registry.transforms.has(entity) || col.is_debug) {
            return;
        }

        const mat3& model_matrix = registry.static_transforms.has(entity)
                                       ? registry.static_transforms.get(entity).model_matrix
                                       : to_optimized_model_matrix(registry.transforms.get(entity));
        const vec2 pos = vec2(model_matrix[2]);
        const auto& box = PhysicsSystem::get_world_aabb(col.box, model_matrix);

        collision_spatial_hash.insert_aabb(pos, box, entity);
    });
}

void PhysicsSystem::initialize(const int a_priority) {
    init_coll_meshes();
    logger.info("Created %u meshes", collision_meshes.size());
    GameSystem::initialize(a_priority);
}

void PhysicsSystem::step(const float dt) {
    const float step_seconds = dt / 1000.f;

    // Clear collisions from the last step
    registry.collisions.clear();

    const auto& p_transform = g_player.transform();
    // We double the culling distance so players don't notice entities being right where they left them
    const float culling_dist = 2 * RenderSystem::get_instance()->get_culling_radius();
    const float min_simulation_dist_2 = culling_dist * culling_dist;

    registry.motions.for_each([&](const Entity& entity, Motion& motion) {
        if (registry.particle_generator_groups.has(entity)) {
            for (auto& generator : registry.particle_generator_groups.get(entity).generators) {
                if (generator.type == "FOOTSTEP_DUST") {
                    if (length2(motion.velocity) <
                        GlobalPlayer::FOOTSTEP_VELOCITY_THRESHOLD * GlobalPlayer::FOOTSTEP_VELOCITY_THRESHOLD) {
                        generator.is_active = false;
                        break;
                    }

                    constexpr float FOOTSTEP_RATE = 30.f;
                    const float footstep_count = length2(motion.velocity) / FOOTSTEP_RATE * FOOTSTEP_RATE;
                    generator.spawn_params.particles_per_second = footstep_count;
                    generator.is_active = true;
                }
            }
        }

        if (length2(motion.velocity) <= EPSILON) {
            return;
        }

        if (!registry.transforms.has(entity)) {
            logger.error("Entity %d has motion but no transform, skipping physics for this entity", entity.id());
            return;
        }
        auto& transform = registry.transforms.get(entity);

        // Do not simulate physics for entities that are too far away from the player
        if (length2(transform.position - p_transform.position) > min_simulation_dist_2) {
            return;
        }

        // Assume can only collide with textured entities since we need their
        // size, if we add invisible barriers later this may change (or we can
        // just use invisible textures)
        if (!registry.sprites.has(entity)) {
            return;
        }

        if (length2(p_transform.position - transform.position) > g_player.fov() * g_player.fov()) {
            return;
        }

        const bool has_collider = registry.colliders.has(entity);
        const vec2 texture_size = registry.sprites.get(entity).texture.get_size() * abs(transform.scale);
        AABB hitbox = AABB(texture_size, registry.particles.has(entity) ? false : true);
        if (has_collider) {
            const Collider& col = registry.colliders.get(entity);
            hitbox = col.mesh_bounds.find(CollisionType::MOVEMENT) == col.mesh_bounds.end()
                         ? col.box
                         : col.mesh_bounds.at(CollisionType::MOVEMENT).box;
        }

        motion.velocity += motion.acceleration * step_seconds;
        const float dx = motion.velocity.x * step_seconds;
        const vec2 original_pos = transform.position;

        transform.position.x += dx;
        if (Map::get_instance()->is_collidable(hitbox, transform)) {
            transform.position.x -= dx;
        } else if (has_collider && check_collisions(entity, transform)) {
            if (registry.colliders.get(entity).box.block_movement) {
                transform.position.x -= dx;
            }
        }

        const float dy = motion.velocity.y * step_seconds;
        transform.position.y += dy;
        if (Map::get_instance()->is_collidable(hitbox, transform)) {
            transform.position.y -= dy;
        } else if (has_collider && check_collisions(entity, transform)) {
            if (registry.colliders.get(entity).box.block_movement) {
                transform.position.y -= dy;
            }
        }

        if (has_collider) {
            upsert_entity_in_spatial_hash(entity, transform.position, transform.scale, hitbox);
        }

        if (!registry.particle_generator_groups.has(entity)) {
            return;
        }

        for (auto& generator : registry.particle_generator_groups.get(entity).generators) {
            if (generator.type == "FOOTSTEP_DUST") {
                if (length2(transform.position - original_pos) < EPSILON) {
                    generator.is_active = false;
                    break;
                }
            }
        }
    });

    // Check all deadlys against other entities for collisions and apply damage
    registry.deadlys.for_each([&](const Entity& entity, const auto&) {
        if (!registry.transforms.has(entity) || !registry.colliders.has(entity)) {
            logger.warn("Entity %d has deadly component but is missing transform or collider, skipping", entity.id());
        }

        const auto& transform = registry.transforms.get(entity);
        check_collisions(entity, transform, CollisionType::ATTACK);
    });
}

std::string PhysicsSystem::get_system_name() {
    return "PhysicsSystem";
}
