#include <fstream>
#include <nlohmann/json.hpp>

#include "core/logger.hpp"
#include "creature_definitions.hpp"
#include "item_definitions.hpp"
#include "systems/creatures/behaviour_tree_ai.hpp"

using json = nlohmann::json;

// Global instances
std::array<ItemDefinition, MAX_ITEMS> item_definitions;
std::array<CreatureDefinition, MAX_CREATURES> creature_definitions;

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
    {"TWIG", TWIG},
    {"PEBBLE", PEBBLE},
    {"LOG", LOG},
    {"APPLE", APPLE},
    {"SEASHELL", SEASHELL},
    {"WOODEN_AXE", WOODEN_AXE},
    {"SHELL_SWORD", SHELL_SWORD},
    {"BONE_SWORD", BONE_SWORD},
    {"SLEEPING_BAG", SLEEPING_BAG},
    {"RABBIT_FOOT", RABBIT_FOOT},
    {"RABBIT_MEAT", RABBIT_MEAT},
    {"WINGS", WINGS},
    {"BEEF", BEEF},
    {"LEATHER", LEATHER},
    {"FEATHERS", FEATHERS},
    {"POULTRY", POULTRY},
    {"BOSTON_CREAM_DOUGHNUT", BOSTON_CREAM_DOUGHNUT},
    {"PELT", PELT},
    {"SLIME_BALL", SLIME_BALL},
    {"BONES", BONES},
    {"BLUE_MOON_WEED_FLOWER", BLUE_MOON_WEED_FLOWER},
    {"MAP", MAP},
    {"MAX_ITEMS", MAX_ITEMS}
};

std::unordered_map<std::string, CreatureType> string_to_creature = {
    {"BUNNY", BUNNY},
    {"COW", COW},
    {"CHICKEN", CHICKEN},
    {"GOOSE", GOOSE},
    {"WOLF", WOLF},
    {"SLIME", SLIME},
    {"SKELETON", SKELETON},
    {"MIMIC", MIMIC},
    {"MAX_CREATURES", MAX_CREATURES}
};

std::unordered_map<std::string, AnimationState> string_to_anim_state = {
    {"IDLE",   AnimationState::IDLE},
    {"WALK",   AnimationState::WALK},
    {"ATTACK", AnimationState::ATTACK},
    {"HURT",   AnimationState::HURT},
    {"EAT",    AnimationState::EAT},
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
    std::ifstream f(path);
    if (!f.is_open()) {
        logger.fatal("Failed to open item definitions file: %s", path.c_str());
        return;
    }

    json data = json::parse(f);
    for (auto& [key, val] : data.items()) {
        if (string_to_item.find(key) == string_to_item.end()) {
            logger.warn("Unknown item type in JSON: %s", key.c_str());
            continue;
        }

        const ItemType type = string_to_item[key];
        ItemDefinition& def = item_definitions[type];

        def.clean_name = val["clean_name"].get<std::string>();
        def.is_placeable = val["is_placeable"].get<bool>();
        def.is_equipable = val["is_equipable"].get<bool>();
        def.tooltip = val["tooltip"].get<std::string>();

        if (val.contains("max_stack")) {
            def.max_stack = val["max_stack"].get<int>();
        } else {
            def.max_stack = MAX_STACK;
        }

        if (val.contains("tool_definition")) {
            auto& td = val["tool_definition"];
            std::vector<ItemType> allowed_items;
            for (auto& i : td["allowed_items"]) {
                allowed_items.push_back(string_to_item[i.get<std::string>()]);
            }
            std::vector<CreatureType> allowed_creatures;
            for (auto& c : td["allowed_creatures"]) {
                allowed_creatures.push_back(string_to_creature[c.get<std::string>()]);
            }

            def.tool_definition =
                std::make_unique<ToolDefinition>(td["damage"].get<int>(), td["range"].get<float>(),
                                                 td["cooldown_ms"].get<float>(), allowed_items, allowed_creatures);
        }

        if (val.contains("recipe")) {
            for (auto& r : val["recipe"]) {
                def.recipe.emplace_back(string_to_item[r["item"].get<std::string>()], r["quantity"].get<int>());
            }
        }
    }
}

void load_creature_definitions(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) {
        logger.fatal("Failed to open creature definitions file: %s", path.c_str());
        return;
    }

    json data = json::parse(f);
    for (auto& [key, val] : data.items()) {
        if (string_to_creature.find(key) == string_to_creature.end()) {
            logger.warn("Unknown creature type in JSON: %s", key.c_str());
            continue;
        }

        const CreatureType type = string_to_creature[key];
        CreatureDefinition& def = creature_definitions[type];

        def.name = val["name"].get<std::string>();
        def.behavior = string_to_behavior[val["behavior"].get<std::string>()];
        def.health = val["health"].get<int>();
        def.damage = val["damage"].get<int>();
        def.speed = val["speed"].get<int>();
        def.detection_radius = val["detection_radius"].get<float>();
        def.attack_radius = val["attack_radius"].get<float>();
        def.scale = val["scale"].get<float>();
        def.anim_interval = val["anim_interval"].get<float>();

        auto& aabb = val["aabb"];
        const float half_width = aabb["half_width"].get<float>();
        const float half_height = aabb["half_height"].get<float>();
        def.aabb = AABB(half_height, half_height, half_width, half_width);

        for (auto& d : val["drops"]) {
            def.drops.push_back({string_to_item[d["item"].get<std::string>()], d["min"].get<int>(), d["max"].get<int>(),
                                 d["chance"].get<float>()});
        }

        // AI
        const std::string ai_type = val["ai_type"].get<std::string>();
        auto& ai_params = val["ai_params"];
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
        std::string prefix = val["texture_prefix"].get<std::string>();
        std::string path_part = behavior_to_path_part(def.behavior);

        if (val.contains("texture_rows")) {
            const std::string sheet_path = "creatures/" + path_part + "/" + prefix + "/" + prefix;
            for (auto& [anim_key, row_val] : val["texture_rows"].items()) {
                if (string_to_anim_state.find(anim_key) == string_to_anim_state.end()) {
                    logger.warn("Unknown anim state in texture_rows: %s", anim_key.c_str());
                    continue;
                }
                AnimationState state = string_to_anim_state[anim_key];
                def.textures[state] =
                    SpriteSheetInfo{sheet_path, row_val["row"].get<int>(), row_val["frames"].get<int>()};
            }
        } else {
            const std::string base_path = "creatures/" + path_part + "/" + prefix + "/";
            def.textures[AnimationState::IDLE] = SpriteSheetInfo{base_path + "idle", 0, 4};
            def.textures[AnimationState::WALK] = SpriteSheetInfo{base_path + "walk", 0, 4};
            if (def.name == "Chicken") {
                def.textures[AnimationState::EAT] = SpriteSheetInfo{base_path + "eat", 0, 4};
            }
            if (def.behavior == CreatureBehavior::NEUTRAL || def.behavior == CreatureBehavior::HOSTILE) {
                const std::string attack_name = (ai_type == "mimic") ? "chew" : "attack";
                def.textures[AnimationState::ATTACK] = SpriteSheetInfo{base_path + attack_name, 0, 4};
                def.textures[AnimationState::HURT] = SpriteSheetInfo{base_path + "hurt", 0, 4};
            }
        }
    }
}
