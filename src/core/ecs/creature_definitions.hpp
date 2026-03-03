#pragma once

#include <array>
#include <vector>

#include "item_definitions.hpp"
#include "systems/creatures/behaviour_tree_ai.hpp"
#include "systems/creatures/creature_ai.hpp"
#include "systems/creatures/creature_constants.hpp"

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

inline std::string creature_texture_path(CreatureBehavior behaviour, std::string name) {
    switch (behaviour) {
        case CreatureBehavior::PASSIVE:
            return "creatures/passive/" + name;
        case CreatureBehavior::NEUTRAL:
            return "creatures/neutral/" + name;
        case CreatureBehavior::HOSTILE:
            return "creatures/hostile/" + name;
    }
    return "";
}

inline AABB make_creature_aabb(float half_width, float half_height) {
    return AABB(half_height, half_height, half_width, half_width);
}

inline const CreatureDefinitionTable creature_definitions = [] {
    CreatureDefinitionTable c{};
    // clang-format off
    // ================ Passive =============== //
    c[CreatureType::BUNNY] = {
        "Bunny",
        CreatureBehavior::PASSIVE,
        1,
        0,
        25,
        0.f,
        0.f,
        2.0f,
        150.0f,
        make_creature_aabb(2.8f, 2.4f),
        {{RABBIT_FOOT, 1, 1, 0.2f}, {RABBIT_MEAT, 1, 1, 0.8f}},
        make_passive_tree(/*flee_radius=*/50.f),
        {
            {AnimationState::WALK, creature_texture_path(CreatureBehavior::PASSIVE, "bunny/walk")},
            {AnimationState::IDLE, creature_texture_path(CreatureBehavior::PASSIVE, "bunny/idle")}
        }
    };

    c[CreatureType::COW] = {
        "Cow",
        CreatureBehavior::PASSIVE,
        4,
        0,
        5,
        0.f,
        0.f,
        5.0f,
        100.0f,
        make_creature_aabb(2.5f, 1.7f),
        {{BEEF, 1, 2, 1.0f}, {LEATHER, 0, 1, 0.7f}},
        make_passive_2_tree(/*flee_radius=*/50.f),
        {
            {AnimationState::WALK, creature_texture_path(CreatureBehavior::PASSIVE, "cow/walk")},
            {AnimationState::IDLE, creature_texture_path(CreatureBehavior::PASSIVE, "cow/idle")},
        }
    };

    c[CreatureType::CHICKEN] = {
        "Chicken",
        CreatureBehavior::PASSIVE,
        3,
        0,
        20,
        0.f,
        0.f,
        0.75f,
        150.0f,
        make_creature_aabb(6.5f, 8.0f),
        {{FEATHERS, 1, 3, 1.0f}, {POULTRY, 1, 1, 1.0f}},
        make_passive_2_tree(/*flee_radius=*/50.f),
        {
            {AnimationState::EAT, creature_texture_path(CreatureBehavior::PASSIVE, "chicken/eat")},
            {AnimationState::IDLE, creature_texture_path(CreatureBehavior::PASSIVE, "chicken/idle")},
            {AnimationState::WALK, creature_texture_path(CreatureBehavior::PASSIVE, "chicken/walk")}
        }
    };

    // ================ Neutral =============== //
    c[CreatureType::GOOSE] = {
        "Goose",
        CreatureBehavior::NEUTRAL,
        5,
        1,
        15,
        10.f,
        5.0f,
        3.0f,
        100.0f,
        make_creature_aabb(2.9f, 3.5f),
        {{BOSTON_CREAM_DOUGHNUT, 1, 1, 0.2f}, {FEATHERS, 1, 2, 1.0f}},
        make_neutral_tree(/*attack_radius=*/10.0f),
        {
            {AnimationState::IDLE, creature_texture_path(CreatureBehavior::NEUTRAL, "goose/idle")},
            {AnimationState::ATTACK, creature_texture_path(CreatureBehavior::NEUTRAL, "goose/attack")},
            {AnimationState::WALK, creature_texture_path(CreatureBehavior::NEUTRAL, "goose/walk")}}
    };

    // ================ Hostile =============== //
    c[CreatureType::SLIME] = {
        "Slime",
        CreatureBehavior::HOSTILE,
        2,
        3,
        10,
        5.0f,
        1.0f,
        0.75f,
        150.0f,
        make_creature_aabb(8.0f, 9.3f),
        {{SLIME_BALL, 1, 2, 1.0f}},
        make_chase_attack_tree(/*detection_radius=*/50.f, /*attack_radius=*/10.0f),
        {
            {AnimationState::WALK, creature_texture_path(CreatureBehavior::HOSTILE, "lightblue_slime/walk")},
            {AnimationState::IDLE, creature_texture_path(CreatureBehavior::HOSTILE, "lightblue_slime/idle")},
            {AnimationState::HURT, creature_texture_path(CreatureBehavior::HOSTILE, "lightblue_slime/hurt")},
        }
    };

    c[CreatureType::SKELETON] = CreatureDefinition{
        "Skeleton",
        CreatureBehavior::HOSTILE,
        5,
        3,
        10,
        10.f,
        2.0f,
        3.0f,
        300.0f,
        make_creature_aabb(2.2f, 3.8f),
        {{BONES, 1, 2, 1.0f}},
        make_chase_attack_tree(/*detection_radius=*/50.f, /*attack_radius=*/10.0f),
        {
            {AnimationState::WALK, creature_texture_path(CreatureBehavior::HOSTILE, "skeleton/walk")},
            {AnimationState::IDLE, creature_texture_path(CreatureBehavior::HOSTILE, "skeleton/idle")},
            {AnimationState::ATTACK, creature_texture_path(CreatureBehavior::HOSTILE, "skeleton/attack")},
            {AnimationState::HURT, creature_texture_path(CreatureBehavior::HOSTILE, "skeleton/hurt")}
        }
    };

    c[CreatureType::MIMIC] = {
        "Mimic",
        CreatureBehavior::HOSTILE,
        1,
        3,
        10,
        10.f,
        10.0f,
        2.0f,
        360.0f,
        make_creature_aabb(7.4f, 5.3f),
        {{BLUE_MOON_WEED_FLOWER, 1, 1, 1.0f}},
        make_mimic_tree(/*trigger_radius=*/50.f, /*attack_radius=*/10.0f),
        {
            {AnimationState::IDLE, creature_texture_path(CreatureBehavior::HOSTILE, "mimic/idle")},
            {AnimationState::ATTACK, creature_texture_path(CreatureBehavior::HOSTILE, "mimic/chew")},
        }
    };
    // clang-format on

    return c;
}();
