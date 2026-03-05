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

struct CreatureDefinition {
    std::string name;
    CreatureBehavior behavior;
    int health;
    int damage;
    int speed;
    float detection_radius;
    float attack_radius;
    float scale;
    float anim_interval;  // Time in milliseconds between animation frames (varies per creature)
    AABB aabb;            // Local-space collider box before transform scale is applied
    std::vector<DropEntry> drops;
    std::unique_ptr<CreatureAI> ai_update;
    std::unordered_map<AnimationState, std::string> textures;

    CreatureDefinition() = default;
    CreatureDefinition(const CreatureDefinition& other);
    CreatureDefinition& operator=(const CreatureDefinition& other);
};

inline constexpr std::size_t MAX_CREATURE_TYPES = static_cast<std::size_t>(CreatureType::MAX_CREATURES);

struct CreatureDefinitionTable {
    std::array<CreatureDefinition, MAX_CREATURE_TYPES> cdt;

    const CreatureDefinition& operator[](CreatureType t) const {
        return cdt[static_cast<std::size_t>(t)];
    }

    CreatureDefinition& operator[](CreatureType t) {
        return cdt[static_cast<std::size_t>(t)];
    }
};

extern CreatureDefinitionTable creature_definitions;

void load_creature_definitions(const std::string& path);
