#include "physics_system.hpp"

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/tiled_map.hpp"

constexpr float EPSILON = 1e-6;

void PhysicsSystem::initialize(const int a_priority) {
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
        vec2& hitbox_size = registry.sprites.get(entity).texture.get_size();
        const bool has_aabb = registry.aabbs.has(entity);

        const float dx = motion.velocity.x * step_seconds;
        transform.position.x += dx;
        if (g_player.entity().id() == entity.id()) {
            hitbox_size = {HITBOX_WIDTH, HITBOX_HEIGHT};
        }

        if (TiledMap::get_instance()->is_collidable(hitbox_size, transform.position)) {
            transform.position.x -= dx;
        }
        if (has_aabb && check_collisions(entity, transform)) {
            transform.position.x -= dx;
        }

        const float dy = motion.velocity.y * step_seconds;
        transform.position.y += dy;
        if (TiledMap::get_instance()->is_collidable(hitbox_size, transform.position)) {
            transform.position.y -= dy;
        }
        if (has_aabb && check_collisions(entity, transform)) {
            transform.position.y -= dy;
        }
    });
}

std::string PhysicsSystem::get_system_name() {
    return "PhysicsSystem";
}
