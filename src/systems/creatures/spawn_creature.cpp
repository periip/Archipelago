#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/sound_engine.hpp"
#include "creatures_system.hpp"
#include "render/anchors.hpp"
#include "render/sprite_handler.hpp"
#include "systems/physics/physics_system.hpp"

void CreatureSystem::spawn_system(const float elapsed_ms) {
    spawn_countdown -= elapsed_ms;
    if (spawn_countdown > 0.0f) {
        return;
    }

    spawn_countdown = SPAWN_COOLDOWN;
    constexpr auto type = static_cast<CreatureType>(1);


    spawn_creature_of_type(type);


    registry.sprites.insert(
        entity, SpriteHandler::create_sprite("creatures/hostile/lightblue_slime/front", LayerType::OBJECTS));
     registry.animates.emplace(entity, 100, true);
     registry.aabbs.emplace(entity);
}

void CreatureSystem::spawn_creature_of_type(CreatureType type) {
    const CreatureDefinition& def = creature_definitions[type];
    logger.info("Spawning: " + std::string(def.name));

    auto entity = Entity();
    Creature& creature = registry.creatures.emplace(entity);

    creature.type = type;
    creature.speed = static_cast<float>(def.speed);
    creature.detection_radius = def.detection_radius;
    creature.attack_radius = def.attack_radius;
    creature.state = CreatureState::WANDERING;
    creature.wander_cooldown = WANDER_COOLDOWN;
    creature.anim_state = AnimationState::IDLE;

    const vec2 spawn_point = Map::get_instance()->get_random_valid_position();

    auto& transform = registry.transforms.emplace(entity, spawn_point, 0.f);
    auto& motion = registry.motions.emplace(entity);
    registry.healths.emplace(entity, Health{def.health});

    logger.info("Spawning at: (%s)", glm::to_string(spawn_point));

    // adds a diamond-hitbox to the enemy as well
    const MeshPoint top_center = {vec2(0.f, 1.f)};
    const MeshPoint bottom_center = {vec2(0.f, -1.f)};
    const MeshPoint left_center = {vec2(-1.f, 0.f)};
    const MeshPoint right_center = {vec2(1.f, 0.f)};
    const Triangle t_1 = {{top_center, left_center, right_center}};
    const Triangle t_2 = {{bottom_center, left_center, right_center}};
    const TriangleMesh tm = {{t_1, t_2}};
    TriangleMesh& tree_tm = registry.trigmeshes.insert(entity, tm);
    PhysicsSystem::get_instance()->update_mesh(tree_tm, transform);

    // Minimalistic health bar
    auto health_bar_entity = Entity();
    registry.transforms.emplace(health_bar_entity, health_bar_entity, entity, vec2(0.f, 0.5f), 0.f, vec2(0.25f * 0.25f),
                                transform);
    registry.sprites.insert(health_bar_entity,
                            SpriteHandler::create_sprite("rectangle", LayerType::OBJECTS_HUD, Anchors::BOTTOM));

    transform.rotation = 0.f;
    motion.velocity = {0.f, 0.f};
    transform.position = spawn_point;

    registry.sprites.emplace(entity, SpriteHandler::create_sprite(std::string(def.texture_root), LayerType::OBJECTS));
    registry.aabbs.emplace(entity);

    // Only hostile/neutral creatures register as deadly
    if (def.behavior != CreatureBehavior::PASSIVE) {
        registry.deadlys.emplace(entity, Deadly{def.damage});

        // Creatures have one hp
        registry.healths.insert(entity, {1});
    }
}
