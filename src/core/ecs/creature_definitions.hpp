#pragma once

#include <array>
#include <string_view>
#include <vector>

#include "item_definitions.hpp"
#include "systems/creatures/creature_ai.hpp"
#include "systems/creatures/creature_constants.hpp"
#include "systems/creatures/flee_decorator.hpp"
#include "systems/creatures/hostile/mimic_ai.hpp"
#include "systems/creatures/neutral/chase_attack_detector.hpp"
#include "systems/creatures/passive/wander_ai.hpp"

enum class CreatureType { BUNNY, COW, CHICKEN, GOOSE, SLIME, SKELETON, MIMIC, MAX_CREATURES };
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
            return "creatures/passive/" + name;
        case CreatureBehavior::NEUTRAL:
            return "creatures/neutral/" + name;
        case CreatureBehavior::HOSTILE:
            return "creatures/hostile/" + name;
    }
    return "";
}

inline const CreatureDefinitionTable creature_definitions = [] {
    CreatureDefinitionTable c{};

    // ================ Passive =============== //
    c[CreatureType::BUNNY] = {"Bunny",
                              creature_texture_path(CreatureBehavior::PASSIVE, "bunny/idle"),
                              CreatureBehavior::PASSIVE,
                              1,
                              0,
                              5,
                              0.f,
                              0.f,
                              {{ItemType::RABBIT_FOOT, 1, 1, 0.2f}, {ItemType::RABBIT_MEAT, 1, 1, 0.8f}},
                              {},  // ai_params unused — values live in decorators now
                              std::make_unique<FleeDecorator>(std::make_unique<WanderAI>(WANDER_COOLDOWN, 200.f),
                                                              /*flee_distance=*/20.f,
                                                              /*flee_radius=*/10.f)};

    c[CreatureType::COW] = {"Cow",
                            creature_texture_path(CreatureBehavior::PASSIVE, "cow/idle"),
                            CreatureBehavior::PASSIVE,
                            4,
                            0,
                            1,
                            0.f,
                            0.f,
                            {{ItemType::BEEF, 1, 2, 1.0f}, {ItemType::LEATHER, 0, 1, 0.7f}},
                            {},
                            std::make_unique<WanderAI>(WANDER_COOLDOWN, 200.f)};

    c[CreatureType::CHICKEN] = {"Chicken",
                                creature_texture_path(CreatureBehavior::PASSIVE, "chicken/idle"),
                                CreatureBehavior::PASSIVE,
                                3,
                                0,
                                4,
                                0.f,
                                0.f,
                                {{ItemType::FEATHERS, 1, 3, 1.0f}, {ItemType::CHICKEN, 1, 1, 1.0f}},
                                {},
                                std::make_unique<FleeDecorator>(std::make_unique<WanderAI>(WANDER_COOLDOWN, 200.f),
                                                                /*flee_distance=*/40.f,
                                                                /*flee_radius=*/10.f)};

    // ================ Neutral =============== //
    c[CreatureType::GOOSE] = {"Goose",
                              creature_texture_path(CreatureBehavior::NEUTRAL, "goose/idle"),
                              CreatureBehavior::NEUTRAL,
                              5,
                              1,
                              3,
                              150.f,
                              40.f,
                              {{ItemType::BOSTON_CREAM_DOUGHNUT, 1, 1, 0.2f}, {ItemType::FEATHERS, 1, 2, 1.0f}},
                              {},
                              std::make_unique<ChaseAttackDecorator>(std::make_unique<WanderAI>(WANDER_COOLDOWN, 100.f),
                                                                     /*detection_radius=*/150.f,
                                                                     /*attack_radius=*/40.f)};

    // ================ Hostile =============== //
    c[CreatureType::SLIME] = {"Slime",
                              creature_texture_path(CreatureBehavior::HOSTILE, "lightblue_slime/idle"),
                              CreatureBehavior::HOSTILE,
                              2,
                              3,
                              2,
                              100.f,
                              30.f,
                              {{ItemType::SLIME_BALL, 1, 2, 1.0f}},
                              {},
                              std::make_unique<ChaseAttackDecorator>(std::make_unique<WanderAI>(WANDER_COOLDOWN, 150.f),
                                                                     /*detection_radius=*/100.f,
                                                                     /*attack_radius=*/40.f)};

    c[CreatureType::SKELETON] = {
        "Skeleton",
        creature_texture_path(CreatureBehavior::HOSTILE, "skeleton/idle"),
        CreatureBehavior::HOSTILE,
        5,
        3,
        2,
        150.f,
        40.f,
        {{ItemType::BONES, 1, 2, 1.0f}},
        {},
        std::make_unique<ChaseAttackDecorator>(std::make_unique<WanderAI>(WANDER_COOLDOWN, 150.f),
                                               /*detection_radius=*/150.f,
                                               /*attack_radius=*/40.f)};

    c[CreatureType::MIMIC] = {
        "Mimic",
        creature_texture_path(CreatureBehavior::HOSTILE, "mimic/idle"),
        CreatureBehavior::HOSTILE,
        1,
        0,
        2,
        100.f,
        30.f,
        {{ItemType::BLUE_MOON_WEED_FLOWER, 1, 1, 1.0f}},
        {},
        std::make_unique<MimicAI>()  // fully custom, stays as its own class
    };

    return c;
}();
