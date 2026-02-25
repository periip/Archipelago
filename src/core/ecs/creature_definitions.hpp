#pragma once

#include <array>
#include <string_view>
#include <vector>

#include "item_definitions.hpp"

enum class CreatureType { BUNNY, COW, CHICKEN, GOOSE, WOLF, SLIME, SKELETON, MIMIC, MAX_CREATURES };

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
    int damage;
    int speed;
    float detection_radius;
    float attack_radius;
    std::vector<DropEntry> drops;
};

inline constexpr std::size_t creature_type_cast(CreatureType t) {
    return static_cast<std::size_t>(t);
}

inline constexpr std::size_t MAX_CREATURE_TYPES = creature_type_cast(CreatureType::MAX_CREATURES);

inline const std::array<CreatureDefinition, MAX_CREATURE_TYPES> creature_definitions = [] {
    std::array<CreatureDefinition, MAX_CREATURE_TYPES> c{};

    // Passive
    c[creature_type_cast(CreatureType::BUNNY)] =
        CreatureDefinition{"Bunny", CreatureBehavior::PASSIVE,
                           1,       
                           0,
                           5,       
                           0.0f,
                           0.0f,    
                           {{ItemType::RABBIT_FOOT, 1, 1, 0.2f}, {ItemType::RABBIT_MEAT, 1, 1, 0.8f}}};

    c[creature_type_cast(CreatureType::COW)] =
        CreatureDefinition{"Cow", CreatureBehavior::PASSIVE,
                           4,     
                           0,
                           1,     
                           0.0f,
                           0.0f,  
                           {{ItemType::BEEF, 1, 2, 1.0f}, {ItemType::LEATHER, 0, 1, 0.7f}}};

    c[creature_type_cast(CreatureType::CHICKEN)] =
        CreatureDefinition{"Chicken", CreatureBehavior::PASSIVE,
                           3,         
                           0,
                           4,         
                           0.0f,
                           0.0f,      
                           {{ItemType::FEATHERS, 1, 3, 1.0f}, {ItemType::CHICKEN, 1, 1, 1.0f}}};

    // Neutral
    c[creature_type_cast(CreatureType::GOOSE)] =
        CreatureDefinition{"Canada Goose",
                           CreatureBehavior::NEUTRAL,
                           5,
                           1,
                           3,
                           150.f,
                           40.f,
                           {{ItemType::BOSTON_CREAM_DOUGHNUT, 1, 1, 0.2f}, {ItemType::FEATHERS, 1, 2, 1.0f}}};

    c[creature_type_cast(CreatureType::WOLF)] =
        CreatureDefinition{"Wolf", CreatureBehavior::NEUTRAL, 7, 2, 5, 200.f, 40.f, {{ItemType::PELT, 1, 1, 1.0f}}};

    // Hostile
    c[creature_type_cast(CreatureType::SLIME)] = CreatureDefinition{
        "Slime", CreatureBehavior::HOSTILE, 2, 3, 2, 100.f, 30.f, {{ItemType::SLIME_BALL, 1, 2, 1.0f}}};

    c[creature_type_cast(CreatureType::SKELETON)] = CreatureDefinition{
        "Skeleton", CreatureBehavior::HOSTILE, 5, 3, 2, 150.f, 40.f, {{ItemType::BONES, 1, 2, 1.0f}}};

    c[creature_type_cast(CreatureType::MIMIC)] = CreatureDefinition{
        "Mimic", CreatureBehavior::HOSTILE, 1, 0, 2, 100.f, 30.f, {{ItemType::BLUE_MOON_WEED_FLOWER, 1, 1, 1.0f}}};

    return c;
}();
