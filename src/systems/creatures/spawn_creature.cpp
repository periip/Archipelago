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

// Spawns creatures at random locations on the map at a fixed interval, until the quota for each creature type is met
void CreatureSystem::spawn_system(const float elapsed_ms) {
    spawn_countdown -= elapsed_ms;
    if (spawn_countdown > 0.f) {
        return;
    }
    spawn_countdown = SPAWN_COOLDOWN;

    for (const auto& [type, quota] : SPAWN_QUOTA) {
        if (spawn_counts[type] < quota) {
            if (!spawn_creature_of_type(type)) {
                continue;
            }
            spawn_counts[type]++;
        }
    }
}

void CreatureSystem::pre_spawn_creatures() {
    // TODO(Perry): automate this based on CreatureDefinition, need to add extra variable for prespawning to SpawnZone
    const CreatureDefinition& def = creature_definitions[CreatureType::CHICKEN];
    const std::vector<vec2> chicken_tiles =
        SpawnPointGenerator::get_instance()->generate_points("chicken", def.aabb, 1.f);
    for (const vec2 pos : chicken_tiles) {
        spawn_creature(pos, CreatureType::CHICKEN);
    }
}

bool CreatureSystem::spawn_creature_of_type(CreatureType type) {
    const CreatureDefinition& def = creature_definitions[type];
    logger.info("Spawning: " + std::string(def.name));

    // TODO(Perry): this shit will just straight out not return anything if it can't find anything
    //  - should retry more? Or find an open space instead to optimize performance
    const vec2 spawn_point =
        SpawnPointGenerator::get_instance()->get_random_valid_position(to_lower_case(def.name), def.aabb, def.scale);
    if (spawn_point == vec2(-1.f, -1.f)) {
        return false;
    }

    spawn_creature(spawn_point, type);
    return true;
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
