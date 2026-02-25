#pragma once

#include <array>
#include <string_view>
#include <vector>

#include "core/ecs/ai_context.hpp"
#include "item_definitions.hpp"

enum class CreatureType { BUNNY, COW, CHICKEN, GOOSE, WOLF, SLIME, SKELETON, MIMIC, MAX_CREATURES };
enum class CreatureBehavior { PASSIVE, NEUTRAL, HOSTILE };

struct AIContext;
void bunny_ai_update(AIContext& ctx);
void cow_ai_update(AIContext& ctx);
void chicken_ai_update(AIContext& ctx);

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
    AIUpdate ai_update;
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

inline const CreatureDefinitionTable creature_definitions = [] {
    CreatureDefinitionTable c{};

    // Passive
    c[CreatureType::BUNNY] =
        CreatureDefinition{"Bunny",
                           "assets/textures/creatures/passive/bunny",
                           CreatureBehavior::PASSIVE,
                           1,
                           0,
                           5,
                           0.0f,
                           0.0f,
                           {{ItemType::RABBIT_FOOT, 1, 1, 0.2f}, {ItemType::RABBIT_MEAT, 1, 1, 0.8f}},
                           bunny_ai_update};

    c[CreatureType::COW] = CreatureDefinition{"Cow",
                                              "assets/textures/creatures/passive/cow",
                                              CreatureBehavior::PASSIVE,
                                              4,
                                              0,
                                              1,
                                              0.0f,
                                              0.0f,
                                              {{ItemType::BEEF, 1, 2, 1.0f}, {ItemType::LEATHER, 0, 1, 0.7f}},
                                              cow_ai_update};

    c[CreatureType::CHICKEN] = CreatureDefinition{"Chicken",
                                                  "assets/textures/creatures/passive/chicken",
                                                  CreatureBehavior::PASSIVE,
                                                  3,
                                                  0,
                                                  4,
                                                  0.0f,
                                                  0.0f,
                                                  {{ItemType::FEATHERS, 1, 3, 1.0f}, {ItemType::CHICKEN, 1, 1, 1.0f}},
                                                  chicken_ai_update};

    // Neutral
    c[CreatureType::GOOSE] =
        CreatureDefinition{"Goose",
                           "assets/textures/creatures/passive/goose",
                           CreatureBehavior::NEUTRAL,
                           5,
                           1,
                           3,
                           150.f,
                           40.f,
                           {{ItemType::BOSTON_CREAM_DOUGHNUT, 1, 1, 0.2f}, {ItemType::FEATHERS, 1, 2, 1.0f}},
                           nullptr};

    c[CreatureType::WOLF] = CreatureDefinition{"Wolf",
                                               "assets/textures/creatures/passive/wolf",
                                               CreatureBehavior::NEUTRAL,
                                               7,
                                               2,
                                               5,
                                               200.f,
                                               40.f,
                                               {{ItemType::PELT, 1, 1, 1.0f}},
                                               nullptr};

    // Hostile
    c[CreatureType::SLIME] = CreatureDefinition{
        "Slime", "assets/textures/creatures/passive/slime", CreatureBehavior::HOSTILE, 2, 3, 2, 100.f,
        30.f,    {{ItemType::SLIME_BALL, 1, 2, 1.0f}}};

    c[CreatureType::SKELETON] = CreatureDefinition{"Skeleton",
                                                   "assets/textures/creatures/passive/skeleton",
                                                   CreatureBehavior::HOSTILE,
                                                   5,
                                                   3,
                                                   2,
                                                   150.f,
                                                   40.f,
                                                   {{ItemType::BONES, 1, 2, 1.0f}},
                                                   nullptr};

    c[CreatureType::MIMIC] = CreatureDefinition{"Mimic",
                                                "assets/textures/creatures/passive/mimic",
                                                CreatureBehavior::HOSTILE,
                                                1,
                                                0,
                                                2,
                                                100.f,
                                                30.f,
                                                {{ItemType::BLUE_MOON_WEED_FLOWER, 1, 1, 1.0f}},
                                                nullptr};

    return c;
}();
