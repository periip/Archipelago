#pragma once

#include <array>
#include <string_view>
#include <vector>

#include "item_definitions.hpp"
#include "systems/creatures/creature_ai_base.hpp"
#include "systems/creatures/creature_constants.hpp"
#include "systems/creatures/hostile/hostile_ai.hpp"
#include "systems/creatures/hostile/mimic_ai.hpp"
#include "systems/creatures/neutral/neutral_ai.hpp"
#include "systems/creatures/passive/passive_ai.hpp"

class BunnyAI;
class ChickenAI;
class CowAI;
class GooseAI;
class WolfAI;
class SlimeAI;
class SkeletonAI;
class MimicAI;

enum class CreatureType { BUNNY, COW, CHICKEN, GOOSE, WOLF, SLIME, SKELETON, MIMIC, MAX_CREATURES };
enum class CreatureBehavior { PASSIVE, NEUTRAL, HOSTILE };

struct DropEntry {
    ItemType item;
    int min = 1;
    int max = 1;
    float chance = 1.0f;
};

struct CreatureAIParams {
    // Passive AI
    float flee_radius = 0.f;
    float flee_distance = 0.f;

    // Neutral & Hostile
    float attack_radius = 0.f;

    // All
    float wander_cooldown = 1000.f;
    float wander_radius = 150.f;
};

struct CreatureDefinition {
    std::string name;
    std::string texture_root;
    CreatureBehavior behavior;
    int health;
    int damage;
    int speed;
    float detection_radius;
    float attack_radius;
    std::vector<DropEntry> drops;
    CreatureAIParams ai_params;
    std::unique_ptr<CreatureAI> ai_update;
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
            return "assets/textures/creatures/passive/" + name;
        case CreatureBehavior::NEUTRAL:
            return "assets/textures/creatures/neutral/" + name;
        case CreatureBehavior::HOSTILE:
            return "assets/textures/creatures/hostile/" + name;
    }
    return "";
}

inline const CreatureDefinitionTable creature_definitions = [] {
    CreatureDefinitionTable c{};

    // clang-format off
    // ================ Passive =============== //
    c[CreatureType::BUNNY] = CreatureDefinition {
        "Bunny",
        "bunny",
        CreatureBehavior::PASSIVE,
        1,
        0,
        5,
        0.0f,
        0.0f,
        {{ItemType::RABBIT_FOOT, 1, 1, 0.2f}, {ItemType::RABBIT_MEAT, 1, 1, 0.8f}},
        CreatureAIParams{120.f, 200.f, 0.f, WANDER_COOLDOWN, 200.f}, // flee_radius, flee_distance, attack_radius, wander_cooldown, wander_radius
        std::make_unique<BunnyAI>()
    };

    c[CreatureType::COW] = CreatureDefinition {
        "Cow",
        "floater_3",
        CreatureBehavior::PASSIVE,
        4,
        0,
        1,
        0.0f,
        0.0f,
        {{ItemType::BEEF, 1, 2, 1.0f}, {ItemType::LEATHER, 0, 1, 0.7f}},
        CreatureAIParams{120.f, 200.f, 0.f, WANDER_COOLDOWN, 200.f}, // flee_radius, flee_distance, attack_radius, wander_cooldown, wander_radius
        std::make_unique<CowAI>()
    };

    c[CreatureType::CHICKEN] = CreatureDefinition {
        "Chicken",
        creature_texture_path(CreatureBehavior::PASSIVE, "chicken"),
        CreatureBehavior::PASSIVE,
        3,
        0,
        4,
        0.0f,
        0.0f,
        {{ItemType::FEATHERS, 1, 3, 1.0f}, {ItemType::CHICKEN, 1, 1, 1.0f}},
        CreatureAIParams{120.f, 200.f, 0.f, WANDER_COOLDOWN, 200.f}, // flee_radius, flee_distance, attack_radius, wander_cooldown, wander_radius
        std::make_unique<ChickenAI>()
    };

    // ================ Neutral =============== //
    c[CreatureType::GOOSE] = CreatureDefinition {
        "Goose",
        creature_texture_path(CreatureBehavior::NEUTRAL, "goose"),
        CreatureBehavior::NEUTRAL,
        5,
        1,
        3,
        150.f,
        40.f,
        {{ItemType::BOSTON_CREAM_DOUGHNUT, 1, 1, 0.2f}, {ItemType::FEATHERS, 1, 2, 1.0f}},
        CreatureAIParams{0.f, 0.f, 40.f, WANDER_COOLDOWN, 100.f}, // attack_radius, wander
        std::make_unique<GooseAI>()
    };

    c[CreatureType::WOLF] = CreatureDefinition {
        "Wolf",
        creature_texture_path(CreatureBehavior::NEUTRAL, "wolf"),
        CreatureBehavior::NEUTRAL,
        7,
        2,
        5,
        200.f,
        40.f,
        {{ItemType::PELT, 1, 1, 1.0f}},
        CreatureAIParams{0.f, 0.f, 40.f, WANDER_COOLDOWN, 100.f}, // attack_radius, wander
        std::make_unique<WolfAI>()
    };

    // ================ Hostile =============== //
    c[CreatureType::SLIME] = CreatureDefinition {
        "Slime",
        creature_texture_path(CreatureBehavior::HOSTILE, "slime"),
        CreatureBehavior::HOSTILE,
        2,
        3,
        2,
        100.f,
        30.f,
        {{ItemType::SLIME_BALL, 1, 2, 1.0f}},
        CreatureAIParams{0.f,0.f,40.f, WANDER_COOLDOWN, 150.f}, // attack_radius, wander
        std::make_unique<SlimeAI>()
    };

    c[CreatureType::SKELETON] = CreatureDefinition {
        "Skeleton",
        creature_texture_path(CreatureBehavior::HOSTILE, "skeleton"),
        CreatureBehavior::HOSTILE,
        5,
        3,
        2,
        150.f,
        40.f,
        {{ItemType::BONES, 1, 2, 1.0f}},
        CreatureAIParams{0.f,0.f,40.f, WANDER_COOLDOWN, 150.f}, // attack_radius, wander
        std::make_unique<SkeletonAI>()
    };

    c[CreatureType::MIMIC] = CreatureDefinition {
        "Mimic",
        creature_texture_path(CreatureBehavior::HOSTILE, "mimic"),
        CreatureBehavior::HOSTILE,
        1,
        0,
        2,
        100.f,
        30.f,
        {{ItemType::BLUE_MOON_WEED_FLOWER, 1, 1, 1.0f}},
        CreatureAIParams{0.f,0.f,40.f, WANDER_COOLDOWN, 150.f}, // attack_radius, wander
        std::make_unique<MimicAI>()
    };

    return c;
}();
