#include "core/ecs/components.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "core/sound_engine.hpp"
#include "core/spawn_point_generator.hpp"
#include "creatures_system.hpp"
#include "glm/ext/vector_float2.hpp"
#include "render/animation_state_handler.hpp"
#include "render/sprite_handler.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/time_system.hpp"

namespace {
std::unordered_map<CreatureType, int> spawn_counts;
}

// Quota for each creature type. Once the number of a creature type reaches the quota, no more of that type will be
// spawned
// TODO (Gurman): JSON
static const std::unordered_map<CreatureType, int> SPAWN_QUOTA = {{"BUNNY", 10}, {"COW", 10},      {"CHICKEN", 10},
                                                                  {"GOOSE", 8},  {"SLIME", 15},    {"SKELETON", 30},
                                                                  {"MIMIC", 15}, {"SCORPION", 25}, {"SPIDER", 30}};


// Spawns creatures at random locations on the map at a fixed interval, until the quota for each creature type is met
void CreatureSystem::spawn_system(const float elapsed_ms) {
    spawn_countdown -= elapsed_ms;
    if (spawn_countdown > 0.f) {
        return;
    }
    spawn_countdown = SPAWN_COOLDOWN;

    logger.debug("Spawning creatures...");

    for (const auto& [type, quota] : SPAWN_QUOTA) {
        bool is_time_of_day = false;
        for (const auto& time_of_day : creature_definitions[type].spawn_time) {
            if (TimeSystem::get_instance()->is_time_of_day(time_of_day)) {
                is_time_of_day = true;
                break;
            }
        }

        if (spawn_counts[type] < quota && is_time_of_day) {
            if (!spawn_creature_of_type(type)) {
                continue;
            }
            spawn_counts[type]++;
        }
    }
}

void CreatureSystem::pre_spawn_creatures() {
    // TODO(Leave)(Perry): automate this based on CreatureDefinition, need to add extra variable for prespawning to
    // SpawnZone
    const CreatureDefinition& def = creature_definitions["CHICKEN"];
    const std::vector<vec2> chicken_tiles =
        SpawnPointGenerator::get_instance()->generate_points("chicken", def.aabb, 1.f);
    for (const vec2 pos : chicken_tiles) {
        spawn_creature(pos, "CHICKEN");
    }

    const auto& skele_def = creature_definitions["SKELETON"];

    for (int i = 0; i < 20; i++) {
        const vec2 pos = SpawnPointGenerator::get_instance()->get_random_valid_position(
            to_lower_case(skele_def.name), skele_def.aabb, skele_def.scale);
        if (pos != vec2(-1.f, -1.f)) {
            spawn_creature(pos, "SKELETON");
        }
    }
}

bool CreatureSystem::spawn_creature_of_type(const CreatureType& type) {
    const CreatureDefinition& def = creature_definitions[type];
    logger.info("Spawning: " + std::string(def.name));

    const vec2 spawn_point =
        SpawnPointGenerator::get_instance()->get_random_valid_position(to_lower_case(def.name), def.aabb, def.scale);
    if (spawn_point == vec2(-1.f, -1.f)) {
        return false;
    }

    spawn_creature(spawn_point, type);
    return true;
}

Entity CreatureSystem::spawn_creature(vec2 pos, const CreatureType& type) {
    const CreatureDefinition& def = creature_definitions[type];

    auto entity = Entity();

    Creature& creature = registry.creatures.emplace(entity);
    creature.type = type;
    creature.speed = static_cast<float>(def.speed);
    // TODO(gurman): This can't be the same as attack radius because its the size of the attack projectile
    creature.attack_damage = def.damage;
    creature.state = CreatureState::IDLE;
    creature.timers.wander_cooldown = Randomizer::get_random_float(0.f, WANDER_COOLDOWN);
    creature.is_aggro = false;
    creature.is_triggered = false;

    logger.info("Spawning at: (%s)", glm::to_string(pos).c_str());

    registry.transforms.emplace(entity, pos, 0.f, vec2(def.scale, abs(def.scale)));
    auto& motion = registry.motions.emplace(entity);
    motion.velocity = {0.f, 0.f};

    registry.healths.emplace(entity, def.health);
    if (def.mesh_bounds.size()) {
        registry.colliders.insert(
            entity, Collider{PhysicsSystem::generate_aabb_from_mesh(def.mesh_bounds.at(CollisionType::ATTACK)),
                             def.mesh_bounds});
    } else {
        registry.colliders.insert(entity, Collider{def.aabb, {}});
    }

    registry.debug_meshes.emplace(entity);

    const auto idle_it = def.textures.find(CreatureState::IDLE);
    if (idle_it == def.textures.end()) {
        logger.error("Creature '%s' has no IDLE texture  check creatures.json", def.name.c_str());
        throw false;
    }

    const SpriteSheetInfo& idle_info = idle_it->second;
    auto& sprite = registry.sprites.emplace(
        entity, SpriteHandler::create_sprite(idle_info.path, LayerType::OBJECTS, Anchors::CENTER, idle_info.row, 0));
    auto& animate = registry.animates.emplace(entity);
    AnimationStateHandler::add_animate_item(animate, sprite, true, def.anim_interval);

    registry.footsteps.emplace(entity, to_snake_case(to_lower_case(creature.type)), 333.f, 0.4f);

    registry.saveables.emplace(entity);

    return entity;
}

bool CreatureSystem::spawn_test(vec2 pos) {
    const CreatureType& type = "SKELETON";
    const CreatureDefinition& def = creature_definitions[type];

    const float cross_type_spacing = 32.f;

    // Test position collision with spatial hash
    if (SpawnPointGenerator::get_instance()->check_aabb_collision(
            pos, def.aabb, def.scale, cross_type_spacing, SpawnPointGenerator::get_instance()->get_spatial_hash())) {
        return false;
    }

    spawn_creature(pos, type);
    return true;
}
