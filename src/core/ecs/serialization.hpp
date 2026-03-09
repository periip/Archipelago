#pragma once

#include "../../json/glm.hpp"
#include "../logger.hpp"
#include "components.hpp"
#include "creature_definitions.hpp"
#include "item_definitions.hpp"
#include "systems/render_system.hpp"

inline Logger& get_serial_logger() {
    static auto logger = Logger("Serialization", LoggerCategory::Core);
    return logger;
}

// clang-format off
NLOHMANN_JSON_SERIALIZE_ENUM(WeatherType, {
     {WeatherType::CLEAR, "CLEAR"}, 
     {WeatherType::CLOUDY, "CLOUDY"}, 
     {WeatherType::RAIN, "RAIN"}, 
     {WeatherType::COUNT, "COUNT"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(TideState, {
    {TideState::LOW, "LOW"},
    {TideState::INCREASING, "INCREASING"},
    {TideState::HIGH, "HIGH"},
    {TideState::DECREASING, "DECREASING"},
    {TideState::COUNT, "COUNT"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(TutorialGoalId, {
    {TutorialGoalId::MOVE_W, "MOVE_W"},
    {TutorialGoalId::MOVE_A, "MOVE_A"},
    {TutorialGoalId::MOVE_S, "MOVE_S"},
    {TutorialGoalId::MOVE_D, "MOVE_D"},
    {TutorialGoalId::OPEN_INVENTORY, "OPEN_INVENTORY"},
    {TutorialGoalId::OPEN_CRAFTING, "OPEN_CRAFTING"},
    {TutorialGoalId::OPEN_MAP, "OPEN_MAP"},
    {TutorialGoalId::ATTACK, "ATTACK"},
    {TutorialGoalId::SCROLL_HOTBAR, "SCROLL_HOTBAR"},
    {TutorialGoalId::HOTBAR_1, "HOTBAR_1"},
    {TutorialGoalId::HOTBAR_2, "HOTBAR_2"},
    {TutorialGoalId::HOTBAR_3, "HOTBAR_3"},
    {TutorialGoalId::COUNT, "COUNT"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(CreatureState, {
    {CreatureState::IDLE, "IDLE"},
    {CreatureState::WANDERING, "WANDERING"},
    {CreatureState::FLEEING, "FLEEING"},
    {CreatureState::ATTACKING, "ATTACKING"},
    {CreatureState::CHASING, "CHASING"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(AnimationState, {
    {AnimationState::IDLE, "IDLE"},
    {AnimationState::WALK, "WALK"},
    {AnimationState::TURN, "TURN"},
    {AnimationState::EAT, "EAT"},
    {AnimationState::ATTACK, "ATTACK"},
    {AnimationState::HURT, "HURT"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(CreatureType, {
    {CreatureType::BUNNY, "BUNNY"},
    {CreatureType::COW, "COW"},
    {CreatureType::CHICKEN, "CHICKEN"},
    {CreatureType::GOOSE, "GOOSE"},
    {CreatureType::WOLF, "WOLF"},
    {CreatureType::SLIME, "SLIME"},
    {CreatureType::SKELETON, "SKELETON"},
    {CreatureType::MIMIC, "MIMIC"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(CreatureBehavior, {
    {CreatureBehavior::PASSIVE, "PASSIVE"},
    {CreatureBehavior::NEUTRAL, "NEUTRAL"},
    {CreatureBehavior::HOSTILE, "HOSTILE"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(ItemType, {
    {ItemType::TWIG, "TWIG"},
    {ItemType::PEBBLE, "PEBBLE"},
    {ItemType::LOG, "LOG"},
    {ItemType::APPLE, "APPLE"},
    {ItemType::SEASHELL, "SEASHELL"},
    {ItemType::WOODEN_AXE, "WOODEN_AXE"},
    {ItemType::SHELL_SWORD, "SHELL_SWORD"},
    {ItemType::BONE_SWORD, "BONE_SWORD"},
    {ItemType::SLEEPING_BAG, "SLEEPING_BAG"},
    {ItemType::RABBIT_FOOT, "RABBIT_FOOT"},
    {ItemType::RABBIT_MEAT, "RABBIT_MEAT"},
    {ItemType::WINGS, "WINGS"},
    {ItemType::BEEF, "BEEF"},
    {ItemType::LEATHER, "LEATHER"},
    {ItemType::FEATHERS, "FEATHERS"},
    {ItemType::POULTRY, "POULTRY"},
    {ItemType::BOSTON_CREAM_DOUGHNUT, "BOSTON_CREAM_DOUGHNUT"},
    {ItemType::PELT, "PELT"},
    {ItemType::SLIME_BALL, "SLIME_BALL"},
    {ItemType::BONES, "BONES"},
    {ItemType::BLUE_MOON_WEED_FLOWER, "BLUE_MOON_WEED_FLOWER"},
    {ItemType::MAP, "MAP"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(CollisionType, {
    {CollisionType::MOVEMENT, "MOVEMENT"}, 
    {CollisionType::ATTACK, "ATTACK"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(LayerType, {
    {LayerType::BACKGROUND, "BACKGROUND"},
    {LayerType::GROUND_OBJECTS, "GROUND_OBJECTS"},
    {LayerType::OBJECTS, "OBJECTS"},
    {LayerType::EFFECTS, "EFFECTS"},
    {LayerType::OBJECTS_HUD, "OBJECTS_HUD"},
    {LayerType::UI, "UI"}
});
// clang-format off

// Struct serialization definitions

// Tutorial Goal
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TutorialGoal, hint_entity, completed, active);

// World State
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(WorldTime, day_duration_ms, time_ms, day, day_progress_ms, todays_weather, tide, current_tide);

// Components
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Creature, type, target_position, speed, detection_radius, attack_range,
                                                attack_damage, wander_cooldown, state, ani_state, last_ani_state,
                                                is_aggro, is_triggered, last_position, stuck_timer, attack_cooldown);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Deadly, damage, allowed_items, allowed_creatures, damage_player);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Lifespan, ms);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Health, hp, max_hp);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Interactable, a_requisites);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Proximity, threshold_distance);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Collision, other);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Inventory, max_stacks, used_stacks, items);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Item, type, count);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Transform, position, rotation, scale, parent, children);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Motion, velocity);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(AABB, top_left, top_right, bottom_left, bottom_right, block_movement);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Triangle, points);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TriangleMesh, trigs);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Collider, box, mesh_bounds);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Animate, loop, timer, interval);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Footstep, sound_group_id, frequency_ms, timer_ms, volume);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MusicMemoryController, is_activated, is_completed, solve_state,
                                                solve_stage, play_sound_timer, play_sound_idx, correct_sequence,
                                                children);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MusicMemoryBlock, id);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Sprite, layer, channel, frame, anchor, texture);

inline void to_json(nlohmann::json& j, const Texture& t) {
    j = {{"path", t.get_path()}};
}

inline void from_json(const nlohmann::json& j, Texture& t) {
    std::string path = j.value("path", "error");
    t = RenderSystem::get_instance()->query_texture(path);
}

// TODO(peyton): How to save tweens w/ function pointers?
// TODO(peyton): Load textures properly
// TODO(peyton): Load anything that isn't saved to the file properly... kill me

// Global pointer to a map used during loading to translate old IDs to new ones
inline std::unordered_map<unsigned int, Entity>* g_load_id_map = nullptr;

inline void to_json(nlohmann::json& j, const Entity& e) {
    j = e.id();
}

inline void from_json(const nlohmann::json& j, Entity& e) {
    unsigned int old_id = 0;
    if (j.is_number_unsigned()) {
        old_id = j.get<unsigned int>();
    } else if (j.is_number_integer()) {
        const auto signed_id = j.get<long long>();
        if (signed_id < 0) {
            get_serial_logger().error("Unable to parse Entity %lld: ID must be a positive integer", signed_id);
            assert(false);
            e = Entity(0);  // fallback
            return;
        }

        const auto clamped = std::min<unsigned long long>(static_cast<unsigned long long>(signed_id),
                                                          std::numeric_limits<unsigned int>::max());
        old_id = static_cast<unsigned int>(clamped);
    } else {
        get_serial_logger().error("Unable to parse Entity: JSON value is not an integer");
        assert(false);
        e = Entity(0);  // fallback
        return;
    }

    if (old_id == 0) {
        e = Entity(0);
        return;
    }

    // If we are currently loading and have a mapping, use it
    if (g_load_id_map) {
        if (g_load_id_map->count(old_id)) {
            e = (*g_load_id_map)[old_id];
        } else {
            get_serial_logger().error("Entity ID %u was not found in the load mapping. An entity reference was serialized but the entity itself was not saved (missing Saveable component?).", old_id);
            assert(false);
            e = Entity(0); // fallback
        }
    } else {
        // Not in a loading context with ID mapping
        assert(false);
        e = Entity(old_id); // fallback
    }
}

void from_json(const nlohmann::json& j, ItemDefinition& def);
void from_json(const nlohmann::json& j, CreatureDefinition& def);
