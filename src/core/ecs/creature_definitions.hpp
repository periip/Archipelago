#pragma once

#include <array>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "components.hpp"
#include "systems/creatures/creature_ai.hpp"

struct DropEntry {
    ItemType item;
    int min = 1;
    int max = 1;
    float chance = 1.0f;
};

struct SpriteSheetInfo {
    std::string path;
    int row = 0;
    int frame_count = 4;
};

struct CreatureDefinition {
    std::string name;
    CreatureBehavior behavior;
    int health;
    int damage;
    int speed;
    float scale;
    float anim_interval;  // Time in milliseconds between animation frames (varies per creature)
    AABB aabb;            // Local-space collider box before transform scale is applied
    std::unordered_map<CollisionType, TriangleMesh> mesh_bounds;
    std::vector<TimeOfDay> spawn_time;
    std::vector<DropEntry> drops;
    std::unique_ptr<CreatureAI> ai_update;
    std::unordered_map<AnimationState, SpriteSheetInfo> textures;

    CreatureDefinition() = default;
    CreatureDefinition(const CreatureDefinition& other);
    CreatureDefinition& operator=(const CreatureDefinition& other);
};

extern std::unordered_map<std::string, CreatureDefinition> creature_definitions;

void load_creature_definitions(const std::string& path);
