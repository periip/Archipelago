#pragma once

#include "../../json/glm.hpp"
#include "../../systems/creatures/behaviour_tree_ai.hpp"
#include "../logger.hpp"
#include "components.hpp"
#include "creature_definitions.hpp"
#include "item_definitions.hpp"

inline Logger& get_serial_logger() {
    static auto logger = Logger("Serialization", LoggerCategory::Core);
    return logger;
}

// clang-format off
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
// clang-format off

// Struct serialization definitions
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
// TODO(peyton): How to save tweens w/ function pointers?
// TODO(peyton): Load textures properly
// TODO(peyton): Load anything that isn't saved to the file properly... kill me

inline void to_json(nlohmann::json& j, const Entity& e) {
    j = e.id();
}

inline void from_json(const nlohmann::json& j, Entity& e) {
    if (j.is_number_unsigned()) {
        e = Entity(j.get<unsigned int>());
        return;
    }

    if (j.is_number_integer()) {
        const auto signed_id = j.get<long long>();
        if (signed_id <= 0) {
            get_serial_logger().error("Unable to parse Entity %lld: ID must be a positive integer", signed_id);
            assert(false);
            e = Entity(0);  // fallback
            return;
        }

        const auto clamped = std::min<unsigned long long>(static_cast<unsigned long long>(signed_id),
                                                          std::numeric_limits<unsigned int>::max());
        e = Entity(static_cast<unsigned int>(clamped));
        return;
    }
    get_serial_logger().error("Unable to parse Entity: JSON value is not an integer");
    assert(false);
    e = Entity(0);  // fallback
}

inline void from_json(const nlohmann::json& j, ItemDefinition& def) {
    def.clean_name = j.value("clean_name", "");
    def.is_placeable = j.value("is_placeable", false);
    def.is_equipable = j.value("is_equipable", false);
    def.tooltip = j.value("tooltip", "");
    def.max_stack = j.value("max_stack", MAX_STACK);

    if (j.contains("tool_definition")) {
        const auto& tj = j["tool_definition"];

        std::vector<ItemType> allowed_items;
        for (const auto& i : tj.value("allowed_items", std::vector<std::string>{})) {
            allowed_items.push_back(nlohmann::json(i).get<ItemType>());
        }

        std::vector<CreatureType> allowed_creatures;
        for (const auto& c : tj.value("allowed_creatures", std::vector<std::string>{})) {
            allowed_creatures.push_back(nlohmann::json(c).get<CreatureType>());
        }

        def.tool_definition =
            std::make_unique<ToolDefinition>(tj.value("damage", 0), tj.value("range", 0.f),
                                             tj.value("cooldown_ms", 0.f), allowed_items, allowed_creatures);
    } else {
        def.tool_definition.reset();
    }

    if (j.contains("recipe")) {
        for (const auto& r : j["recipe"]) {
            def.recipe.emplace_back(r["item"].get<ItemType>(), r["quantity"].get<int>());
        }
    }
}

inline void from_json(const nlohmann::json& j, CreatureDefinition& def) {
    def.name = j.value("name", "Unknown");
    def.behavior = j.value("behavior", CreatureBehavior::PASSIVE);
    def.health = j.value("health", 1);
    def.damage = j.value("damage", 0);
    def.speed = j.value("speed", 0);
    def.detection_radius = j.value("detection_radius", 0.f);
    def.attack_radius = j.value("attack_radius", 0.f);
    def.scale = j.value("scale", 1.f);
    def.anim_interval = j.value("anim_interval", 100.f);

    if (j.contains("aabb")) {
        const auto& aabb_j = j["aabb"];
        float half_height = aabb_j.value("half_height", 0.f);
        float half_width = aabb_j.value("half_width", 0.f);
        def.aabb = AABB(half_height, half_height, half_width, half_width);
    }

    if (j.contains("drops")) {
        for (const auto& d : j["drops"]) {
            def.drops.push_back(
                {d["item"].get<ItemType>(), d.value("min", 1), d.value("max", 1), d.value("chance", 1.0f)});
        }
    }

    std::string ai_type = j.value("ai_type", "");
    if (j.contains("ai_params")) {
        const auto& params = j["ai_params"];
        if (ai_type == "passive") {
            def.ai_update = make_passive_tree(params.value("flee_radius", 0.f));
        } else if (ai_type == "passive_2") {
            def.ai_update = make_passive_2_tree(params.value("flee_radius", 0.f));
        } else if (ai_type == "neutral") {
            def.ai_update = make_neutral_tree(params.value("attack_radius", 0.f));
        } else if (ai_type == "chase_attack") {
            def.ai_update =
                make_chase_attack_tree(params.value("detection_radius", 0.f), params.value("attack_radius", 0.f));
        } else if (ai_type == "mimic") {
            def.ai_update = make_mimic_tree(params.value("trigger_radius", 0.f), params.value("attack_radius", 0.f));
        }
    }

    std::string prefix = j.value("texture_prefix", "");

    // Convert behavior enum to lowercase string for the folder path
    std::string path_part = nlohmann::json(def.behavior).get<std::string>();
    std::transform(path_part.begin(), path_part.end(), path_part.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    std::string base_path = "creatures/" + path_part + "/" + prefix + "/";

    def.textures[AnimationState::IDLE] = base_path + "idle";
    def.textures[AnimationState::WALK] = base_path + "walk";

    if (ai_type == "passive_2" || def.name == "Chicken") {
        if (def.name == "Chicken") {
            def.textures[AnimationState::EAT] = base_path + "eat";
        }
    }

    if (def.behavior == CreatureBehavior::NEUTRAL || def.behavior == CreatureBehavior::HOSTILE) {
        def.textures[AnimationState::ATTACK] = (ai_type == "mimic") ? base_path + "chew" : base_path + "attack";
        def.textures[AnimationState::HURT] = base_path + "hurt";
    }
}