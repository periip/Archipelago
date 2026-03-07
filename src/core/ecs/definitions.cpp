#include <nlohmann/json.hpp>

#include "core/config.hpp"
#include "core/logger.hpp"
#include "creature_definitions.hpp"
#include "item_definitions.hpp"
#include "systems/creatures/behaviour_tree_ai.hpp"

using json = nlohmann::json;

// Global instances
std::array<ItemDefinition, static_cast<size_t>(ItemType::COUNT)> item_definitions;
std::array<CreatureDefinition, static_cast<size_t>(CreatureType::COUNT)> creature_definitions;

// Copy constructors and assignment operators for deep copying unique_ptrs
ItemDefinition::ItemDefinition(const ItemDefinition& other) :
    clean_name(other.clean_name),
    is_placeable(other.is_placeable),
    is_equipable(other.is_equipable),
    tooltip(other.tooltip),
    recipe(other.recipe),
    max_stack(other.max_stack) {
    if (other.tool_definition) {
        tool_definition = std::make_unique<ToolDefinition>(*other.tool_definition);
    }
}

ItemDefinition& ItemDefinition::operator=(const ItemDefinition& other) {
    if (this != &other) {
        clean_name = other.clean_name;
        is_placeable = other.is_placeable;
        is_equipable = other.is_equipable;
        tooltip = other.tooltip;
        recipe = other.recipe;
        max_stack = other.max_stack;
        if (other.tool_definition) {
            tool_definition = std::make_unique<ToolDefinition>(*other.tool_definition);
        } else {
            tool_definition.reset();
        }
    }
    return *this;
}

CreatureDefinition::CreatureDefinition(const CreatureDefinition& other) :
    name(other.name),
    behavior(other.behavior),
    health(other.health),
    damage(other.damage),
    speed(other.speed),
    detection_radius(other.detection_radius),
    attack_radius(other.attack_radius),
    scale(other.scale),
    anim_interval(other.anim_interval),
    aabb(other.aabb),
    drops(other.drops),
    textures(other.textures) {}

CreatureDefinition& CreatureDefinition::operator=(const CreatureDefinition& other) {
    if (this != &other) {
        name = other.name;
        behavior = other.behavior;
        health = other.health;
        damage = other.damage;
        speed = other.speed;
        detection_radius = other.detection_radius;
        attack_radius = other.attack_radius;
        scale = other.scale;
        anim_interval = other.anim_interval;
        aabb = other.aabb;
        drops = other.drops;
        textures = other.textures;
    }
    return *this;
}

namespace {
Logger logger;

// Mappings
// clang-format off
std::unordered_map<std::string, ItemType> string_to_item = {
    {"TWIG", ItemType::TWIG},
    {"PEBBLE", ItemType::PEBBLE},
    {"LOG", ItemType::LOG},
    {"APPLE", ItemType::APPLE},
    {"SEASHELL", ItemType::SEASHELL},
    {"WOODEN_AXE", ItemType::WOODEN_AXE},
    {"SHELL_SWORD", ItemType::SHELL_SWORD},
    {"BONE_SWORD", ItemType::BONE_SWORD},
    {"SLEEPING_BAG", ItemType::SLEEPING_BAG},
    {"RABBIT_FOOT", ItemType::RABBIT_FOOT},
    {"RABBIT_MEAT", ItemType::RABBIT_MEAT},
    {"WINGS", ItemType::WINGS},
    {"BEEF", ItemType::BEEF},
    {"LEATHER", ItemType::LEATHER},
    {"FEATHERS", ItemType::FEATHERS},
    {"POULTRY", ItemType::POULTRY},
    {"BOSTON_CREAM_DOUGHNUT", ItemType::BOSTON_CREAM_DOUGHNUT},
    {"PELT", ItemType::PELT},
    {"SLIME_BALL", ItemType::SLIME_BALL},
    {"BONES", ItemType::BONES},
    {"BLUE_MOON_WEED_FLOWER", ItemType::BLUE_MOON_WEED_FLOWER},
    {"MAP", ItemType::MAP},
    {"COUNT", ItemType::COUNT}
};

std::unordered_map<std::string, CreatureType> string_to_creature = {
    {"BUNNY", CreatureType::BUNNY},
    {"COW", CreatureType::COW},
    {"CHICKEN", CreatureType::CHICKEN},
    {"GOOSE", CreatureType::GOOSE},
    {"WOLF", CreatureType::WOLF},
    {"SLIME", CreatureType::SLIME},
    {"SKELETON", CreatureType::SKELETON},
    {"MIMIC", CreatureType::MIMIC},
    {"COUNT", CreatureType::COUNT}
};

std::unordered_map<std::string, CreatureBehavior> string_to_behavior = {
    {"PASSIVE", CreatureBehavior::PASSIVE},
    {"NEUTRAL", CreatureBehavior::NEUTRAL},
    {"HOSTILE", CreatureBehavior::HOSTILE}
};
// clang-format on

std::string behavior_to_path_part(const CreatureBehavior b) {
    switch (b) {
        case CreatureBehavior::PASSIVE:
            return "passive";
        case CreatureBehavior::NEUTRAL:
            return "neutral";
        case CreatureBehavior::HOSTILE:
            return "hostile";
    }
    return "";
}
}  // namespace

void load_item_definitions(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();

    for (auto& [key, val] : data.items()) {
        if (string_to_item.find(key) == string_to_item.end()) {
            logger.warn("Unknown item type in JSON: %s", key.c_str());
            continue;
        }

        const ItemType type = string_to_item[key];
        ItemDefinition& def = item_definitions[static_cast<size_t>(type)];

        def.clean_name = cfg.get<std::string>(key, "clean_name");
        def.is_placeable = cfg.get<bool>(key, "is_placeable");
        def.is_equipable = cfg.get<bool>(key, "is_equipable");
        def.tooltip = cfg.get<std::string>(key, "tooltip");
        def.max_stack = cfg.get_optional<int>(key, "max_stack").value_or(MAX_STACK);

        if (val.contains("tool_definition")) {
            std::vector<ItemType> allowed_items;
            for (auto& i : cfg.get<std::vector<std::string>>(key, "tool_definition", "allowed_items")) {
                allowed_items.push_back(string_to_item[i]);
            }
            std::vector<CreatureType> allowed_creatures;
            for (auto& c : cfg.get<std::vector<std::string>>(key, "tool_definition", "allowed_creatures")) {
                allowed_creatures.push_back(string_to_creature[c]);
            }

            def.tool_definition = std::make_unique<ToolDefinition>(
                cfg.get<int>(key, "tool_definition", "damage"), cfg.get<float>(key, "tool_definition", "range"),
                cfg.get<float>(key, "tool_definition", "cooldown_ms"), allowed_items, allowed_creatures);
        }

        if (val.contains("recipe")) {
            auto recipe_json = cfg.get<std::vector<json>>(key, "recipe");
            for (auto& r : recipe_json) {
                def.recipe.emplace_back(string_to_item[r["item"].get<std::string>()], r["quantity"].get<int>());
            }
        }
    }
}

void load_creature_definitions(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();

    for (auto& [key, val] : data.items()) {
        if (string_to_creature.find(key) == string_to_creature.end()) {
            logger.warn("Unknown creature type in JSON: %s", key.c_str());
            continue;
        }

        const CreatureType type = string_to_creature[key];
        CreatureDefinition& def = creature_definitions[static_cast<size_t>(type)];

        def.name = cfg.get<std::string>(key, "name");
        def.behavior = string_to_behavior[cfg.get<std::string>(key, "behavior")];
        def.health = cfg.get<int>(key, "health");
        def.damage = cfg.get<int>(key, "damage");
        def.speed = cfg.get<int>(key, "speed");
        def.detection_radius = cfg.get<float>(key, "detection_radius");
        def.attack_radius = cfg.get<float>(key, "attack_radius");
        def.scale = cfg.get<float>(key, "scale");
        def.anim_interval = cfg.get<float>(key, "anim_interval");

        def.aabb = AABB(cfg.get<float>(key, "aabb", "half_height"), cfg.get<float>(key, "aabb", "half_height"),
                        cfg.get<float>(key, "aabb", "half_width"), cfg.get<float>(key, "aabb", "half_width"));

        auto drops_json = cfg.get<std::vector<json>>(key, "drops");
        for (auto& d : drops_json) {
            def.drops.push_back({string_to_item[d["item"].get<std::string>()], d["min"].get<int>(), d["max"].get<int>(),
                                 d["chance"].get<float>()});
        }

        // AI
        const auto ai_type = cfg.get<std::string>(key, "ai_type");
        auto ai_params = cfg.get<json>(key, "ai_params");
        if (ai_type == "passive") {
            def.ai_update = make_passive_tree(ai_params["flee_radius"].get<float>());
        } else if (ai_type == "passive_2") {
            def.ai_update = make_passive_2_tree(ai_params["flee_radius"].get<float>());
        } else if (ai_type == "neutral") {
            def.ai_update = make_neutral_tree(ai_params["attack_radius"].get<float>());
        } else if (ai_type == "chase_attack") {
            def.ai_update = make_chase_attack_tree(ai_params["detection_radius"].get<float>(),
                                                   ai_params["attack_radius"].get<float>());
        } else if (ai_type == "mimic") {
            def.ai_update =
                make_mimic_tree(ai_params["trigger_radius"].get<float>(), ai_params["attack_radius"].get<float>());
        }

        // Textures
        auto prefix = cfg.get<std::string>(key, "texture_prefix");
        std::string path_part = behavior_to_path_part(def.behavior);
        const std::string base_path = "creatures/" + path_part.append("/") + prefix.append("/");

        def.textures[AnimationState::IDLE] = base_path + "idle";
        def.textures[AnimationState::WALK] = base_path + "walk";
        if (ai_type == "passive_2" || def.name == "Chicken") {
            // Chicken has EAT
            if (def.name == "Chicken") {
                def.textures[AnimationState::EAT] = base_path + "eat";
            }
        }
        if (def.behavior == CreatureBehavior::NEUTRAL || def.behavior == CreatureBehavior::HOSTILE) {
            def.textures[AnimationState::ATTACK] = (ai_type == "mimic") ? base_path + "chew" : base_path + "attack";
            def.textures[AnimationState::HURT] = base_path + "hurt";
        }
    }
}
