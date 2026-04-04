#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "components.hpp"

enum class SpawnDeathTweenType : uint8_t {
    NONE = 0,
    FADE_OUT,
    SHRINK_TO_ZERO,
    BOUNCE,
    FLOAT_POS,
    FLOAT_AND_FADE,
    TREE_FALL_AND_FADE,
};

enum class SpawnTweenTargetMode : uint8_t {
    FIXED = 0,
    SPAWN_MINUS_OFFSET,
};

struct SpawnDeathTweenDefinition {
    SpawnDeathTweenType type = SpawnDeathTweenType::NONE;
    float time = 1000.f;
    vec2 target = vec2(0.f);
    SpawnTweenTargetMode target_mode = SpawnTweenTargetMode::FIXED;
    vec2 anchor = vec2(0.f);
};

struct GroundItemSpawnDefinition {
    ItemType item_id;
    std::string sprite;
    int variants = 1;
    float item_scale = 1.f;
    AABB sampling_aabb = AABB(1.f, 1.f, 1.f, 1.f);
    float sampling_scale = 1.f;
    std::vector<DropEntry> drops;
};

struct ResourceNodeSpawnDefinition {
    ItemType node_id;
    std::string sprite;
    std::vector<DropEntry> drops;
    int health = 1;
    float scale = 1.f;
    int variants = 1;

    std::string coll_mesh = "";
    AABB node_aabb = AABB();
    AABB sampling_aabb = AABB(3.f, 4.f, 2.f, 2.f);
    bool sampling_aabb_from_mesh = false;

    SpawnDeathTweenDefinition death_tween;
    ParticleType particle_type = "";
    float particle_probability = 1.f;
};

struct MapLocationSpawnDefinition {
    ItemType item_id;
    std::string sprite;
    int variants = 1;
    float scale = 1.f;
    std::optional<std::string> note_id;
};

extern std::unordered_map<std::string, GroundItemSpawnDefinition> ground_item_spawn_definitions;
extern std::unordered_map<std::string, ResourceNodeSpawnDefinition> resource_node_spawn_definitions;
extern std::unordered_map<std::string, MapLocationSpawnDefinition> map_location_spawn_definitions;

void load_spawn_definitions(const std::string& path);
