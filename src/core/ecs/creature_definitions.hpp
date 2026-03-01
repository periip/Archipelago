#pragma once

#include <array>
#include <string_view>
#include <vector>

#include "item_definitions.hpp"
#include "systems/creatures/creature_ai.hpp"
#include "systems/creatures/flee_decorator.hpp"
#include "systems/creatures/passive/passive_ai.hpp"

enum class CreatureType { BUNNY, COW, CHICKEN, GOOSE, WOLF, SLIME, SKELETON, MIMIC, MAX_CREATURES };
enum class CreatureBehavior { PASSIVE, NEUTRAL, HOSTILE };

struct DropEntry {
    ItemType item;
    int min = 1;
    int max = 1;
    float chance = 1.0f;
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
            return "assets/textures/creatures/passive" + name;
        case CreatureBehavior::NEUTRAL:
            return "assets/textures/creatures/neutral" + name;
        case CreatureBehavior::HOSTILE:
            return "assets/textures/creatures/hostile" + name;
    }
    return "";
}

inline const CreatureDefinitionTable creature_definitions = [] {
    CreatureDefinitionTable c{};

    // clang-format off
    // ================ Passive =============== //
    c[CreatureType::BUNNY] = CreatureDefinition {
        "Bunny",
        creature_texture_path(CreatureBehavior::PASSIVE, "Bunny"),CreatureBehavior::PASSIVE,
        1,
        0,
        5,
        0.0f,
        0.0f,
        {{RABBIT_FOOT, 1, 1, 0.2f}, {RABBIT_MEAT, 1, 1, 0.8f}},
        std::make_unique<FleeDecorator>(
            std::make_unique<PassiveAI>(WANDER_COOLDOWN, 200.f),
            200.f,
            120.f)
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
        {{BEEF, 1, 2, 1.0f}, {LEATHER, 0, 1, 0.7f}},
        std::make_unique<PassiveAI>(WANDER_COOLDOWN, 300.f)
    };

    c[CreatureType::CHICKEN] = CreatureDefinition {
        "Chicken",
        creature_texture_path(CreatureBehavior::PASSIVE, "Chicken"),
        CreatureBehavior::PASSIVE,
        3,
        0,
        4,
        0.0f,
        0.0f,
        {{FEATHERS, 1, 3, 1.0f}, {CHICKEN, 1, 1, 1.0f}},
        std::make_unique<FleeDecorator>(
            std::make_unique<PassiveAI>(WANDER_COOLDOWN * 0.4f, 200.f),
            200.f,
            120.f)
    };

    // ================ Neutral =============== //
    c[CreatureType::GOOSE] = CreatureDefinition {
        "Goose",
        creature_texture_path(CreatureBehavior::NEUTRAL, "Goose"),
        CreatureBehavior::NEUTRAL,
        5,
        1,
        3,
        150.f,
        40.f,
        {{BOSTON_CREAM_DOUGHNUT, 1, 1, 0.2f}, {FEATHERS, 1, 2, 1.0f}},
        nullptr
    };

    c[CreatureType::WOLF] = CreatureDefinition {
        "Wolf",
        creature_texture_path(CreatureBehavior::NEUTRAL, "Wolf"),
        CreatureBehavior::NEUTRAL,
        7,
        2,
        5,
        200.f,
        40.f,
        {{PELT, 1, 1, 1.0f}},
        nullptr
    };

    // ================ Hostile =============== //
    c[CreatureType::SLIME] = CreatureDefinition {
        "Slime",
        creature_texture_path(CreatureBehavior::HOSTILE, "Slime"),
        CreatureBehavior::HOSTILE,
        2,
        3,
        2,
        100.f,
        30.f,
        {{SLIME_BALL, 1, 2, 1.0f}},
        nullptr
    };

    c[CreatureType::SKELETON] = CreatureDefinition {
        "Skeleton",
        creature_texture_path(CreatureBehavior::HOSTILE, "Skeleton"),
        CreatureBehavior::HOSTILE,
        5,
        3,
        2,
        150.f,
        40.f,
        {{BONES, 1, 2, 1.0f}},
        nullptr
    };

    c[CreatureType::MIMIC] = CreatureDefinition {
        "Mimic",
        creature_texture_path(CreatureBehavior::HOSTILE, "Mimic"),
        CreatureBehavior::HOSTILE,
        1,
        0,
        2,
        100.f,
        30.f,
        {{BLUE_MOON_WEED_FLOWER, 1, 1, 1.0f}},
        nullptr
    };
    // clang-format off

    return c;
}();
