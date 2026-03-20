#include "core/ecs/components.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/randomizer.hpp"
#include "core/sound_engine.hpp"
#include "core/spawn_point_generator.hpp"
#include "creatures_system.hpp"
#include "glm/ext/vector_float2.hpp"
#include "render/sprite_handler.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/time_system.hpp"

namespace {
std::unordered_map<CreatureType, int> spawn_counts;
}

// Quota for each creature type. Once the number of a creature type reaches the quota, no more of that type will be
// spawned
static const std::unordered_map<CreatureType, int> SPAWN_QUOTA = {{"BUNNY", 20}, {"COW", 20},      {"CHICKEN", 20},
                                                                  {"GOOSE", 10}, {"SLIME", 15},    {"SKELETON", 125},
                                                                  {"MIMIC", 5},  {"SCORPION", 75}, {"SPIDER", 75}};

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
    // TODO(Perry): automate this based on CreatureDefinition, need to add extra variable for prespawning to SpawnZone
    const CreatureDefinition& def = creature_definitions["CHICKEN"];
    const std::vector<vec2> chicken_tiles =
        SpawnPointGenerator::get_instance()->generate_points("chicken", def.aabb, 1.f);
    for (const vec2 pos : chicken_tiles) {
        spawn_creature(pos, "CHICKEN");
    }

    const std::vector<vec2> valid_tiles = Map::get_instance()->get_valid_tiles("Grass");
    const auto& skele_def = creature_definitions["SKELETON"];
    SpawnPointGenerator::get_instance()->get_random_valid_position(to_lower_case(skele_def.name), skele_def.aabb,
                                                                   skele_def.scale);
    for (int i = 0; i < 20; i++) {
        const vec2 pos = valid_tiles[Randomizer::get_random_int(0, static_cast<int>(valid_tiles.size()) - 1)];
        if (pos != vec2(-1.f, -1.f)) {
            spawn_creature(pos, "SKELETON");
        }
    }
}

bool CreatureSystem::spawn_creature_of_type(const CreatureType& type) {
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

Entity CreatureSystem::spawn_creature(vec2 pos, const CreatureType& type) {
    const CreatureDefinition& def = creature_definitions[type];

    auto entity = Entity();

    Creature& creature = registry.creatures.emplace(entity);
    creature.type = type;
    creature.speed = static_cast<float>(def.speed);
    // TODO(gurman): This can't be the same as attack radius because its the size of the attack projectile
    creature.attack_damage = def.damage;
    creature.state = CreatureState::IDLE;
    creature.wander_cooldown = Randomizer::get_random_float(0.f, WANDER_COOLDOWN);
    creature.ani_state = AnimationState::IDLE;
    creature.last_ani_state = AnimationState::IDLE;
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

    const auto idle_it = def.textures.find(AnimationState::IDLE);
    if (idle_it == def.textures.end()) {
        logger.error("Creature '%s' has no IDLE texture  check creatures.json", def.name.c_str());
        return Entity();
    }

    const SpriteSheetInfo& idle_info = idle_it->second;
    registry.sprites.emplace(
        entity, SpriteHandler::create_sprite(idle_info.path, LayerType::OBJECTS, Anchors::CENTER, idle_info.row, 0));
    creature.ani_state = AnimationState::IDLE;
    creature.last_ani_state = AnimationState::IDLE;
    registry.animates.emplace(entity, def.anim_interval, true);

    registry.saveables.emplace(entity);

    return entity;
}
