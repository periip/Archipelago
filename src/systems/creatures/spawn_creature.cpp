#include "core/ecs/registry.hpp"
#include "core/sound_engine.hpp"
#include "creatures_system.hpp"
#include "render/anchors.hpp"
#include "render/sprite_handler.hpp"
#include "systems/physics/physics_system.hpp"

void CreatureSystem::spawn_system(float elapsed_ms) {
    spawn_countdown -= elapsed_ms;

    if (spawn_countdown <= 0.0f) {
        logger.info("Spawned creature");
        spawn_countdown = SPAWN_COOLDOWN;

        auto entity = Entity();

        Creature& creature = registry.creatures.emplace(entity);

        const vec2 spawn_point = Map::get_instance()->get_random_valid_position();

        auto& transform = registry.transforms.emplace(entity, spawn_point, 0.f);
        auto& motion = registry.motions.emplace(entity);
        motion.velocity = {0, 0};
        logger.info("Spawning at: (%s)", glm::to_string(spawn_point));

        // adds a diamond-hitbox to the enemy as well
        const MeshPoint top_center = {vec2(0.f, 1.f)};
        const MeshPoint bottom_center = {vec2(0.f, -1.f)};
        const MeshPoint left_center = {vec2(-1.f, 0.f)};
        const MeshPoint right_center = {vec2(1.f, 0.f)};
        const Triangle t_1 = {{top_center, left_center, right_center}};
        const Triangle t_2 = {{bottom_center, left_center, right_center}};
        const TriangleMesh tm = {{t_1, t_2}};
        TriangleMesh& creature_tm = registry.trigmeshes.insert(entity, tm);
        PhysicsSystem::get_instance()->update_mesh(creature_tm, transform);

        // Minimalistic health bar
        auto health_bar_entity = Entity();
        registry.transforms.emplace(health_bar_entity, health_bar_entity, entity, vec2(0.f, 0.5f), 0.f,
                                    vec2(0.25f * 0.25f), transform);
        registry.sprites.insert(health_bar_entity,
                                SpriteHandler::create_sprite("rectangle", LayerType::OBJECTS_HUD, Anchors::BOTTOM));

        // all of these are placeholder values, in M2 will hvae multiple
        // creatures, will need to make a libaray of them
        creature.speed = 4.0f;

        creature.detection_radius = 24.0f;
        creature.attack_radius = 3.0f;
        creature.wander_cooldown = 10.0f;

        creature.state = CreatureState::WANDERING;

        registry.sprites.insert(
            entity, SpriteHandler::create_sprite("creatures/hostile/lightblue_slime/front", LayerType::OBJECTS));
        registry.animates.emplace(entity, 100, true);
        registry.aabbs.emplace(entity);

        const AABB b = {};

        std::unordered_map<CollisionType, TriangleMesh> mesh_bounds = {};
        mesh_bounds[CollisionType::MOVEMENT] = creature_tm;

        const Collider col = {b, mesh_bounds};
        registry.colliders.insert(entity, col);

        // Creatures deal one damage on impact
        registry.deadlys.insert(entity, {1});

        // Creatures have one hp
        registry.healths.insert(entity, {1});
    }
}
