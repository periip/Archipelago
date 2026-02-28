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

struct CreatureDefinition {
    std::string name;
    CreatureBehavior behavior;
    int health;
    int damage;
    int speed;
    float detection_radius;
    float attack_radius;
    float scale;
    float anim_interval;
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

inline const CreatureDefinitionTable creature_definitions = [] {
    CreatureDefinitionTable c{};

    // ================ Passive =============== //
    c[CreatureType::BUNNY] = {"Bunny",
                              CreatureBehavior::PASSIVE,
                              1,
                              0,
                              5,
                              0.f,
                              0.f,
                              2.0f,
                              150.0f,
                              {{ItemType::RABBIT_FOOT, 1, 1, 0.2f}, {ItemType::RABBIT_MEAT, 1, 1, 0.8f}},
                              std::make_unique<FleeDecorator>(std::make_unique<WanderAI>(WANDER_COOLDOWN, 200.f),
                                                              /*flee_distance=*/20.f,
                                                              /*flee_radius=*/10.f),
                              {{AnimationState::WALK, creature_texture_path(CreatureBehavior::PASSIVE, "bunny/walk")},
                               {AnimationState::IDLE, creature_texture_path(CreatureBehavior::PASSIVE, "bunny/idle")}}};

    c[CreatureType::COW] = {"Cow",
                            CreatureBehavior::PASSIVE,
                            4,
                            0,
                            1,
                            0.f,
                            0.f,
                            3.0f,
                            100.0f,
                            {{ItemType::BEEF, 1, 2, 1.0f}, {ItemType::LEATHER, 0, 1, 0.7f}},
                            std::make_unique<WanderAI>(WANDER_COOLDOWN, 10.0f),
                            {
                                {AnimationState::WALK, creature_texture_path(CreatureBehavior::PASSIVE, "cow/walk")},
                                {AnimationState::IDLE, creature_texture_path(CreatureBehavior::PASSIVE, "cow/idle")},
                            }};

    c[CreatureType::CHICKEN] = {
        "Chicken",
        CreatureBehavior::PASSIVE,
        3,
        0,
        4,
        0.f,
        0.f,
        1.0f,
        150.0f,
        {{ItemType::FEATHERS, 1, 3, 1.0f}, {ItemType::CHICKEN, 1, 1, 1.0f}},
        std::make_unique<FleeDecorator>(std::make_unique<WanderAI>(WANDER_COOLDOWN, 200.f),
                                        /*flee_distance=*/40.f,
                                        /*flee_radius=*/10.f),
        {{AnimationState::EAT, creature_texture_path(CreatureBehavior::PASSIVE, "chicken/eat")},
         {AnimationState::IDLE, creature_texture_path(CreatureBehavior::PASSIVE, "chicken/idle")},
         {AnimationState::WALK, creature_texture_path(CreatureBehavior::PASSIVE, "chicken/walk")}}};

    // ================ Neutral =============== //
    c[CreatureType::GOOSE] = {"Goose",
                              CreatureBehavior::NEUTRAL,
                              5,
                              1,
                              3,
                              10.f,
                              5.0f,
                              2.0f,
                              100.0f,
                              {{ItemType::BOSTON_CREAM_DOUGHNUT, 1, 1, 0.2f}, {ItemType::FEATHERS, 1, 2, 1.0f}},
                              std::make_unique<ChaseAttackDecorator>(std::make_unique<WanderAI>(WANDER_COOLDOWN, 100.f),
                                                                     /*detection_radius=*/10.f,
                                                                     /*attack_radius=*/ 5.0f),
                              {{AnimationState::IDLE, creature_texture_path(CreatureBehavior::NEUTRAL, "goose/idle")},
                               {AnimationState::ATTACK, creature_texture_path(CreatureBehavior::NEUTRAL, "goose/attack")},
                               {AnimationState::WALK, creature_texture_path(CreatureBehavior::NEUTRAL, "goose/walk")}}};

    // ================ Hostile =============== //
    c[CreatureType::SLIME] = {
        "Slime",
        CreatureBehavior::HOSTILE,
        2,
        3,
        2,
        5.0f,
        1.0f,
        0.5f,
        150.0f,
        {{ItemType::SLIME_BALL, 1, 2, 1.0f}},
        std::make_unique<ChaseAttackDecorator>(std::make_unique<WanderAI>(WANDER_COOLDOWN, 150.f),
                                               /*detection_radius=*/5.0f,
                                               /*attack_radius=*/1.0f),
        {
            {AnimationState::WALK, creature_texture_path(CreatureBehavior::HOSTILE, "lightblue_slime/walk")},
            {AnimationState::IDLE, creature_texture_path(CreatureBehavior::HOSTILE, "lightblue_slime/idle")},
            {AnimationState::HURT, creature_texture_path(CreatureBehavior::HOSTILE, "lightblue_slime/hurt")},
        }};

    c[CreatureType::SKELETON] = {
        "Skeleton",
        CreatureBehavior::HOSTILE,
        5,
        3,
        2,
        10.f,
        2.0f,
        2.0f,
        300.0f,
        {{ItemType::BONES, 1, 2, 1.0f}},
        std::make_unique<ChaseAttackDecorator>(std::make_unique<WanderAI>(WANDER_COOLDOWN, 150.f),
                                               /*detection_radius=*/10.f,
                                               /*attack_radius=*/2.0f),
        {
            {AnimationState::WALK, creature_texture_path(CreatureBehavior::HOSTILE, "skeleton/walk")},
            {AnimationState::IDLE, creature_texture_path(CreatureBehavior::HOSTILE, "skeleton/idle")},
            {AnimationState::ATTACK, creature_texture_path(CreatureBehavior::HOSTILE, "skeleton/attack")},
            {AnimationState::HURT, creature_texture_path(CreatureBehavior::HOSTILE, "skeleton/hurt")}
        }};

    c[CreatureType::MIMIC] = {
        "Mimic",
        CreatureBehavior::HOSTILE,
        1,
        3,
        2,
        10.f,
        10.0f,
        1.0f,
        360.0f,
        {{ItemType::BLUE_MOON_WEED_FLOWER, 1, 1, 1.0f}},
        std::make_unique<MimicAI>(),
        {
            {AnimationState::IDLE, creature_texture_path(CreatureBehavior::HOSTILE, "mimic/idle")},
            {AnimationState::ATTACK, creature_texture_path(CreatureBehavior::HOSTILE, "mimic/attack")},
        }};

    return c;
}();
