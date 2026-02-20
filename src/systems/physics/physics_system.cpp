#include "physics_system.hpp"

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"

constexpr float EPSILON = 1e-6;

void PhysicsSystem::initialize(const int a_priority) {
    logger = Logger("PhysicsSystem", LoggerCategory::System);
    GameSystem::initialize(a_priority);
    logger.info("Successfully initialized PhysicsSystem");
}

void PhysicsSystem::step(const float dt) {
    const float step_seconds = dt / 1000.f;
    for (size_t i = 0; i < registry.motions.components.size(); i++) {
        auto& motion = registry.motions.components[i];

        // TODO(peyton): Decouple position and velocity
        if (glm::length2(motion.velocity) <= EPSILON) {
            continue;
        }

        const Entity entity = registry.motions.entities[i];

        // Assume can only collide with textured entities since we need their
        // size, if we add invisible barriers later this may change (or we can
        // just use invisible textures)
        if (!registry.sprites.has(entity)) {
            continue;
        }

        // TODO(Alex): if anchoring is used in normal objects, we might need to add it to ensure the location of the
        // hitbox is correct
        const vec2& hitbox_size = registry.sprites.get(entity).texture.get_size();
        const bool has_aabb = registry.aabbs.has(entity);

        const float dx = motion.velocity.x * step_seconds;
        motion.position.x += dx;
        if (!Map::get_instance()->is_walkable(hitbox_size, motion.position)) {
            motion.position.x -= dx;
        }
        if (has_aabb && check_collisions(entity, motion.position)) {
            motion.position.x -= dx;
        }

        const float dy = motion.velocity.y * step_seconds;
        motion.position.y += dy;
        if (!Map::get_instance()->is_walkable(hitbox_size, motion.position)) {
            motion.position.y -= dy;
        }
        if (has_aabb && check_collisions(entity, motion.position)) {
            motion.position.y -= dy;
        }
    }
}

bool PhysicsSystem::check_collisions(Entity entity, const vec2& position) {
    AABB aabb = registry.aabbs.get(entity);
    aabb = PhysicsSystem::get_world_aabb(aabb, position);

    for (size_t i = 0; i < registry.aabbs.size(); ++i) {
        Entity other = registry.aabbs.entities[i];
        if (other.id() == entity.id()) {
            continue;
        }
        const AABB& other_box = registry.aabbs.components[i];

        if (!registry.motions.has(other)) {
            continue;
        }

        const AABB other_aabb = PhysicsSystem::get_world_aabb(other_box, registry.motions.get(other).position);
        if (PhysicsSystem::collides(aabb, other_aabb)) {
            return true;
        }
    }

    return false;
}
