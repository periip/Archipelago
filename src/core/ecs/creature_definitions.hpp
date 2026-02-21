#pragma once

#include <array>
#include <string_view>
#include <vector>

#include "item_definitions.hpp"

constexpr size_t MAX_CREATURES = 100;
enum class CreatureType { BUNNY, BUTTERFLY, COW, CHICKEN, GOOSE, WOLF, SLIME, SKELETON, MIMIC };

enum class CreatureBehavior { PASSIVE, NEUTRAL, HOSTILE };

struct DropEntry {
    ItemType item;
    int min = 1;
    int max = 1;
    float chance = 1.0f;
};

struct CreatureDefinition {
    std::string_view name;
    CreatureBehavior behavior;
    int health;
    int speed;
    std::vector<DropEntry> drops;
};

inline constexpr std::size_t creature_type_cast(CreatureType t) {
    return static_cast<std::size_t>(t);
}

inline const std::array<CreatureDefinition, MAX_CREATURES> creature_definitions = [] {
    std::array<CreatureDefinition, MAX_CREATURES> c{};

    // Passive
    c[creature_type_cast(CreatureType::BUNNY)] =
        CreatureDefinition{"Bunny",
                           CreatureBehavior::PASSIVE,
                           1,
                           5,
                           {{ItemType::RABBIT_FOOT, 1, 1, 0.2f}, {ItemType::RABBIT_MEAT, 1, 1, 0.8f}}};

    c[creature_type_cast(CreatureType::BUTTERFLY)] =
        CreatureDefinition{"Butterfly", CreatureBehavior::PASSIVE, 1, 7, {{ItemType::WINGS, 1, 1, 1.0f}}};

    c[creature_type_cast(CreatureType::COW)] =
        CreatureDefinition{"Cow",
                           CreatureBehavior::PASSIVE,
                           4,
                           1,
                           {{ItemType::BEEF, 1, 2, 1.0f}, {ItemType::LEATHER, 0, 1, 0.7f}}};

    c[creature_type_cast(CreatureType::CHICKEN)] =
        CreatureDefinition{"Chicken",
                           CreatureBehavior::PASSIVE,
                           3,
                           4,
                           {{ItemType::FEATHERS, 1, 3, 1.0f}, {ItemType::CHICKEN, 1, 1, 1.0f}}};

    // Neutral
    c[creature_type_cast(CreatureType::GOOSE)] =
        CreatureDefinition{"Goose",
                           CreatureBehavior::NEUTRAL,
                           5,
                           3,
                           {{ItemType::BOSTON_CREAM_DOUGHNUT, 1, 1, 0.2f}, {ItemType::FEATHERS, 1, 2, 1.0f}}};

    c[creature_type_cast(CreatureType::WOLF)] =
        CreatureDefinition{"Wolf", CreatureBehavior::NEUTRAL, 7, 5, {{ItemType::PELT, 1, 1, 1.0f}}};

    // Hostile
    c[creature_type_cast(CreatureType::SLIME)] =
        CreatureDefinition{"Slime", CreatureBehavior::HOSTILE, 2, 2, {{ItemType::SLIME_BALL, 1, 2, 1.0f}}};

    c[creature_type_cast(CreatureType::SKELETON)] =
        CreatureDefinition{"Pirate Skeleton", CreatureBehavior::HOSTILE, 5, 3, {{ItemType::BONES, 1, 2, 1.0f}}};

    c[creature_type_cast(CreatureType::MIMIC)] =
        CreatureDefinition{"Mimic", CreatureBehavior::HOSTILE, 1, 0, {{ItemType::BLUE_MOON_WEED_FLOWER, 1, 1, 1.0f}}};

    return c;
}();
