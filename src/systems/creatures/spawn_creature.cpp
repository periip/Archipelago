#include "core/ecs/components.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/randomizer.hpp"
#include "core/sound_engine.hpp"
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
    {CreatureType::SLIME, 15}, {CreatureType::SKELETON, 10}, {CreatureType::FOX, 10},     {CreatureType::MIMIC, 5}};

int CreatureSystem::count_live(CreatureType type) const {
    int count = 0;
    registry.creatures.for_each([&](const Entity&, const Creature& c) {
        if (c.type == type) {
            count++;
        }
    });
    return count;
}

void CreatureSystem::build_spawn_queue() {
    while (!spawn_queue.empty()) {
        spawn_queue.pop();
    }
    std::vector<std::vector<CreatureType>> by_type;
    for (const auto& [type, quota] : SPAWN_QUOTA) {
        const int needed = quota - count_live(type);
        if (needed > 0) {
            by_type.push_back(std::vector<CreatureType>(needed, type));
        }
    }
    bool added = true;
    size_t i = 0;
    while (added) {
        added = false;
        for (auto& list : by_type) {
            if (i < list.size()) {
                spawn_queue.push(list[i]);
                added = true;
            }
        }
        i++;
    }
    logger.info("Spawn queue: %zu creatures queued", spawn_queue.size());
}


// Spawns creatures at random locations on the map at a fixed interval, until the quota for each creature type is
// met
void CreatureSystem::spawn_system(const float elapsed_ms) {
    spawn_countdown -= elapsed_ms;
    if (spawn_countdown > 0.f) {
        return;
    }
    spawn_countdown = SPAWN_COOLDOWN;

    for (const auto& [type, quota] : SPAWN_QUOTA) {
        if (spawn_counts[type] < quota) {
            spawn_creature_of_type(type);
            spawn_counts[type]++;
        }
    }
}

void CreatureSystem::spawn_creature_of_type(CreatureType type) {
    const CreatureDefinition& def = creature_definitions[static_cast<size_t>(type)];

    // Find a valid spawn point
    const vec2 spawn_point =
        Map::get_instance()->get_random_valid_position((def.aabb.bottom_right - def.aabb.top_left) * def.scale);
    if (spawn_point == vec2(-1.f, -1.f)) {
        logger.warn("No valid spawn point for '%s', skipping", def.name.c_str());
        spawn_counts[type]--;
        return;
    }

    auto entity = Entity();

    Creature& creature = registry.creatures.emplace(entity);
    creature.type = type;
    creature.speed = static_cast<float>(def.speed);
    creature.detection_radius = def.detection_radius;
    // TODO(gurman): This can't be the same as attack radius because its the size of the attack projectile
    // // TODO(gurman): Also add a config for attack cooldown
    creature.attack_range = 1.2f;
    creature.attack_damage = def.damage;
    creature.state = CreatureState::IDLE;
    creature.wander_cooldown = Randomizer::get_random_float(0.f, WANDER_COOLDOWN);
    creature.ani_state = AnimationState::IDLE;
    creature.last_ani_state = AnimationState::IDLE;
    creature.is_aggro = false;
    creature.is_triggered = false;

    registry.transforms.emplace(entity, spawn_point, 0.f, vec2(def.scale));
    registry.motions.emplace(entity);
    registry.healths.emplace(entity, def.health);
    registry.colliders.emplace(entity, Collider{def.aabb, {}});
    registry.footsteps.emplace(entity, to_snake_case(def.name), 400.f, 0.6f);
    registry.debug_meshes.emplace(entity);

    const auto idle_it = def.textures.find(AnimationState::IDLE);
    if (idle_it == def.textures.end()) {
        logger.error("Creature '%s' has no IDLE texture  check creatures.json", def.name.c_str());
        return;
    }

    const SpriteSheetInfo& idle_info = idle_it->second;
    auto& sprite = registry.sprites.emplace(entity, SpriteHandler::create_sprite(idle_info.path, LayerType::OBJECTS));
    sprite.sheet_row = idle_info.row;
    sprite.frame_count = idle_info.frame_count;
    registry.animates.emplace(entity, def.anim_interval, true);

    logger.info("Spawned %s at (%.1f, %.1f)", def.name.c_str(), spawn_point.x, spawn_point.y);
}
