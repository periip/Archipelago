#include "physics_system.hpp"

#include <iostream>

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "systems/player_control_system.hpp"

constexpr float EPSILON = 1e-6;

void PhysicsSystem::initialize(const int a_priority) {
    logger = Logger("PhysicsSystem", LoggerCategory::System);
    GameSystem::initialize(a_priority);
    logger.info("Successfully initialized PhysicsSystem");
}

void PhysicsSystem::step(const float dt) {
    const float step_seconds = dt / 1000.f;

    // Clear collisions from the last step
    registry.collisions.clear();

    for (size_t i = 0; i < registry.motions.components.size(); i++) {
        auto& motion = registry.motions.components[i];

        if (length2(motion.velocity) <= EPSILON) {
            continue;
        }

        auto entity = registry.motions.entities[i];

        // Assume can only collide with textured entities since we need their
        // size, if we add invisible barriers later this may change (or we can
        // just use invisible textures)
        if (!registry.textures.has(entity)) {
            continue;
        }

        if (!registry.transforms.has(entity)) {
            logger.error("Entity %d has motion but no transform, skipping physics for this entity", entity.id());
            continue;
        }

        auto& transform = registry.transforms.get(entity);

        const vec2& hitbox_size = registry.textures.get(entity).get_size();
        const bool has_aabb = registry.aabbs.has(entity);

        const float dx = motion.velocity.x * step_seconds;
        transform.position.x += dx;
        if (!Map::get_instance()->is_walkable(hitbox_size, transform.position)) {
            transform.position.x -= dx;
        }
        if (has_aabb && check_collisions(entity, transform.position)) {
            transform.position.x -= dx;
        }

        const float dy = motion.velocity.y * step_seconds;
        transform.position.y += dy;
        if (!Map::get_instance()->is_walkable(hitbox_size, transform.position)) {
            transform.position.y -= dy;
        }
        if (has_aabb && check_collisions(entity, transform.position)) {
            transform.position.y -= dy;
        }
    }
}
