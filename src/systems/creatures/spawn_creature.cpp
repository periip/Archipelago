#include "core/ecs/components.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "core/sound_engine.hpp"
#include "core/spawn_point_generator.hpp"
#include "core/utilities.hpp"
#include "creatures_system.hpp"
#include "glm/ext/vector_float2.hpp"
#include "render/animation_state_handler.hpp"
#include "render/sprite_handler.hpp"
#include "systems/cleanup_system.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/puzzle/music_memory_puzzle_system.hpp"
#include "systems/time_system.hpp"

namespace {
std::unordered_map<CreatureType, float> spawn_type_cooldowns;
}  // namespace

// Quota for each creature type. Once the number of a creature type reaches the quota, no more of that type will be
// spawned
// TODO (Gurman): JSON
// static const std::unordered_map<CreatureType, int> SPAWN_QUOTA = {{"BUNNY", 10}, {"COW", 10},      {"CHICKEN", 10},
//                                                                  {"GOOSE", 8},  {"SLIME", 30},    {"SKELETON", 30},
//                                                                  {"MIMIC", 15}, {"SCORPION", 50}, {"SPIDER", 60}};

// Spawns creatures at random locations on the map at a fixed interval, until the quota for each creature type is met
void CreatureSystem::spawn_system(const float elapsed_ms) {
    if (!pending_pre_spawns.empty()) {
        int drained = 0;
        while (!pending_pre_spawns.empty() && drained < PRE_SPAWNS_PER_FRAME) {
            const auto& p = pending_pre_spawns.back();
            spawn_creature(p.position, p.type);
            pending_pre_spawns.pop_back();
            drained++;
        }
        return;  // hold off normal spawning until pre-spawn is done
    }

    spawn_countdown -= elapsed_ms;

    // Tick down creature type cooldowns
    for (auto& [type, cd] : spawn_type_cooldowns) {
        cd -= elapsed_ms;
    }

    if (spawn_countdown > 0.f) {
        return;
    }
    spawn_countdown = SPAWN_COOLDOWN;

    const int current_day = Game::get_instance()->world.day;

    int spawns_this_tick = 0;
    // spawn only max spawn creatures per tick
    for (const auto& [name, def] : creature_definitions) {
        if (spawns_this_tick >= MAX_SPAWNS_PER_TICK) {
            break;
        }
        if (spawn_type_cooldowns[name] > 0.f) {
            continue;
        }

        // skip hostiles for day 1 or untill music puzzle comeplete cause we need slimes then
        const bool hostile_unlocked =
            current_day >= 2 || MusicMemoryPuzzleSystem::get_instance()->is_puzzle_completed();
        if (def.behavior == CreatureBehavior::HOSTILE && !hostile_unlocked) {
            continue;
        }
        bool is_time_of_day = false;
        for (const auto& time_of_day : def.spawn_time) {
            if (TimeSystem::get_instance()->is_time_of_day(time_of_day)) {
                is_time_of_day = true;
                break;
            }
        }
        if (!is_time_of_day) {
            continue;
        }
        logger.info("Spawning %s", name.c_str());

        if (spawn_creature_of_type(name)) {
            spawn_type_cooldowns[name] = PER_TYPE_SPAWN_COOLDOWN;
            spawns_this_tick++;
        }
    }
}

void CreatureSystem::pre_spawn_creatures() {
    const vec2 player_spawn = g_player.get_world_spawn();

    for (const auto& [name, def] : creature_definitions) {
        const bool is_daytime_creature =
            std::find(def.spawn_time.begin(), def.spawn_time.end(), TimeOfDay::DAY) != def.spawn_time.end();
        if (!is_daytime_creature) {
            SpawnPointGenerator::get_instance()->generate_creature_points(to_lower_case(def.name), def.aabb, def.scale);
            continue;
        }

        const std::vector<vec2> points =
            SpawnPointGenerator::get_instance()->generate_creature_points(to_lower_case(def.name), def.aabb, def.scale);

        if (def.behavior == CreatureBehavior::HOSTILE) {
            continue;
        }

        const int target = static_cast<int>(static_cast<float>(points.size()) / 3.f);
        int queued = 0;
        for (int i = 0; i < static_cast<int>(points.size()) && queued < target; i++) {
            if (glm::distance2(points[i], player_spawn) < MIN_DISTANCE_FROM_PLAYER_SQ) {
                continue;
            }
            pending_pre_spawns.push_back({points[i], name});
            queued++;
        }
    }
}

bool CreatureSystem::spawn_creature_of_type(const CreatureType& type) {
    const CreatureDefinition& def = creature_definitions[type];
    const AABB& aabb = def.mesh_bounds.find(CollisionType::MOVEMENT) != def.mesh_bounds.end()
                           ? def.mesh_bounds.at(CollisionType::MOVEMENT).box
                           : def.aabb;
    const vec2 player_pos = g_player.transform().position;

    const int MAX_ZONE_ATTEMPTS = 5;
    for (int attempt = 0; attempt < MAX_ZONE_ATTEMPTS; attempt++) {
        const vec2 spawn_point = SpawnPointGenerator::get_instance()->get_random_valid_point(
            to_lower_case(def.name), MIN_DISTANCE_FROM_PLAYER, player_pos);

        if (spawn_point == vec2(-1.f, -1.f)) {
            continue;
        }

        if (glm::distance2(player_pos, spawn_point) > MAX_DISTANCE_FROM_PLAYER_SQ) {
            continue;
        }

        const Entity test_entity = Entity();
        const auto& t = registry.transforms.emplace(test_entity, spawn_point, 0.f, vec2(def.scale, abs(def.scale)));
        registry.colliders.insert(test_entity, {aabb, {}});

        if (PhysicsSystem::get_instance()->check_collisions(test_entity, t)) {
            CleanupSystem::get_instance()->to_remove.insert(test_entity);
            continue;
        }

        CleanupSystem::get_instance()->to_remove.insert(test_entity);
        spawn_creature(spawn_point, type);
        return true;
    }

    return false;
}

Entity CreatureSystem::spawn_creature(vec2 pos, const CreatureType& type) {
    const CreatureDefinition& def = creature_definitions[type];

    auto entity = Entity();

    Creature& creature = registry.creatures.emplace(entity);
    creature.type = type;
    creature.speed = static_cast<float>(def.speed);
    // TODO(gurman): This can't be the same as attack radius because its the size of the attack projectile
    creature.attack_damage = def.damage;
    creature.attack_range = def.range;
    creature.state = CreatureState::IDLE;
    creature.timers.wander_cooldown = Randomizer::get_random_float(0.f, WANDER_COOLDOWN);
    // Add attack cooldown to avoid spawn camping players
    creature.timers.attack_cooldown = 1000.f;
    creature.is_aggro = false;
    creature.is_triggered = false;
    creature.pathfind = CreaturePathfind(500.f);

    // I hate to add this manual line of code but since this is just a special case I'll put it here for now
    if (type == "MIMIC") {
        registry.interactables.emplace(entity);
        registry.proximities.insert(entity, {TILE_SIZE});
    }

    logger.info("Pre-spawning %s", creature.type.c_str());

    const auto& transform = registry.transforms.emplace(entity, pos, 0.f, vec2(def.scale, abs(def.scale)));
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

    PhysicsSystem::get_instance()->upsert_entity_in_spatial_hash(entity, transform.position, transform.scale, def.aabb);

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
    if (SpawnPointGenerator::get_instance()->get_spatial_hash().check_aabb_collision(pos, def.aabb, def.scale,
                                                                                     cross_type_spacing)) {
        return false;
    }

    spawn_creature(pos, type);
    return true;
}

void CreatureSystem::reset() {
    registry.creatures.for_each(
        [&](const Entity& e, const Creature& /*c*/) { CleanupSystem::get_instance()->to_remove.emplace(e); });
}
