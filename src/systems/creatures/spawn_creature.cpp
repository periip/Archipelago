#include "core/ecs/components.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/randomizer.hpp"
#include "core/sound_engine.hpp"
#include "core/spawn_point_generator.hpp"
#include "creatures_system.hpp"
#include "render/sprite_handler.hpp"
#include "systems/physics/physics_system.hpp"

namespace {
std::unordered_map<CreatureType, int> spawn_counts;
}

// Quota for each creature type. Once the number of a creature type reaches the quota, no more of that type will be
// spawned
static const std::unordered_map<CreatureType, int> SPAWN_QUOTA = {
    {CreatureType::BUNNY, 20}, {CreatureType::COW, 20},      {CreatureType::CHICKEN, 20}, {CreatureType::GOOSE, 10},
    {CreatureType::SLIME, 15}, {CreatureType::SKELETON, 10}, {CreatureType::MIMIC, 5}};

// Spawns creatures at random locations on the map at a fixed interval, until the quota for each creature type is
// met
void CreatureSystem::spawn_system(const float elapsed_ms) {
    spawn_countdown -= elapsed_ms;
    if (spawn_countdown > 0.f) {
        return;
    }
    spawn_countdown = SPAWN_COOLDOWN;

    // for (const auto& [type, quota] : SPAWN_QUOTA) {
    //     if (spawn_counts[type] < quota) {
    //         spawn_creature_of_type(type);
    //         spawn_counts[type]++;
    //     }
    // }
    spawn_creatures();
}

void CreatureSystem::spawn_creatures() {
    const CreatureDefinition& def = creature_definitions[CreatureType::CHICKEN];
    std::vector<vec2> chicken_tiles = SpawnPointGenerator::get_instance()->generate_points("chicken", def.aabb, 1.f);
    for (vec2 pos : chicken_tiles) {
        if (spawn_counts[CreatureType::CHICKEN] < SPAWN_QUOTA.at(CreatureType::CHICKEN)) {
            spawn_creature(pos, CreatureType::CHICKEN);
            spawn_counts[CreatureType::CHICKEN]++;
        }
    }
}

void CreatureSystem::spawn_creature(vec2 pos, CreatureType type) {
    const CreatureDefinition& def = creature_definitions[type];

    auto entity = Entity();

    Creature& creature = registry.creatures.emplace(entity);

    // Initialize the creature component of the entity
    creature.type = type;
    creature.speed = static_cast<float>(def.speed);
    creature.detection_radius = def.detection_radius;
    // TODO(gurman): This can't be the same as attack radius because its the size of the attack projectile
    // TODO(gurman): Also add a config for attack cooldown
    creature.attack_range = 1.2f;
    creature.attack_damage = def.damage;
    creature.state = CreatureState::IDLE;
    creature.wander_cooldown = Randomizer::get_random_float(0.f, WANDER_COOLDOWN);
    creature.ani_state = AnimationState::IDLE;
    creature.last_ani_state = AnimationState::IDLE;
    creature.is_aggro = false;
    creature.is_triggered = false;

    logger.info("Spawning at: (%s)", glm::to_string(pos).c_str());

    registry.transforms.emplace(entity, pos, 0.f, vec2(def.scale));
    auto& motion = registry.motions.emplace(entity);
    motion.velocity = {0.f, 0.f};

    registry.footsteps.emplace(entity, to_snake_case(def.name), 400.f, 0.6f);

    registry.healths.emplace(entity, def.health);

    auto idle_it = def.textures.find(AnimationState::IDLE);
    if (idle_it == def.textures.end()) {
        logger.error("Creature '%s' has no IDLE texture defined", def.name.c_str());
        return;
    }

    // Initialize component of the entity with the texture corresponding to animation state of the creature
    registry.sprites.emplace(entity, SpriteHandler::create_sprite(idle_it->second, LayerType::OBJECTS));
    registry.animates.emplace(entity, def.anim_interval, true);
    const Collider col = {def.aabb, {}};
    registry.debug_meshes.emplace(entity);

    registry.colliders.emplace(entity, col);
}

void CreatureSystem::spawn_creature_of_type(CreatureType type) {
    const CreatureDefinition& def = creature_definitions[type];
    logger.info("Spawning: " + std::string(def.name));

    auto entity = Entity();
    const vec2 spawn_point =
        Map::get_instance()->get_random_valid_position((def.aabb.bottom_right - def.aabb.top_left) * def.scale);
    if (spawn_point == vec2(-1.f, -1.f)) {
        return;
    }

    Creature& creature = registry.creatures.emplace(entity);

    // Initialize the creature component of the entity
    creature.type = type;
    creature.speed = static_cast<float>(def.speed);
    creature.detection_radius = def.detection_radius;
    // TODO(gurman): This can't be the same as attack radius because its the size of the attack projectile
    // TODO(gurman): Also add a config for attack cooldown
    creature.attack_range = 1.2f;
    creature.attack_damage = def.damage;
    creature.state = CreatureState::IDLE;
    creature.wander_cooldown = Randomizer::get_random_float(0.f, WANDER_COOLDOWN);
    creature.ani_state = AnimationState::IDLE;
    creature.last_ani_state = AnimationState::IDLE;
    creature.is_aggro = false;
    creature.is_triggered = false;

    logger.info("Spawning at: (%s)", glm::to_string(spawn_point).c_str());

    registry.transforms.emplace(entity, spawn_point, 0.f, vec2(def.scale));
    auto& motion = registry.motions.emplace(entity);
    motion.velocity = {0.f, 0.f};

    registry.footsteps.emplace(entity, to_snake_case(def.name), 400.f, 0.6f);

    registry.healths.emplace(entity, def.health);

    auto idle_it = def.textures.find(AnimationState::IDLE);
    if (idle_it == def.textures.end()) {
        logger.error("Creature '%s' has no IDLE texture defined", def.name.c_str());
        return;
    }

    // Initialize component of the entity with the texture corresponding to animation state of the creature
    registry.sprites.emplace(entity, SpriteHandler::create_sprite(idle_it->second, LayerType::OBJECTS));
    registry.animates.emplace(entity, def.anim_interval, true);
    const Collider col = {def.aabb, {}};
    registry.debug_meshes.emplace(entity);

    registry.colliders.emplace(entity, col);
}
