#include "core/config.hpp"
#include "core/logger.hpp"
#include "creature_definitions.hpp"
#include "item_definitions.hpp"
#include "serialization.hpp"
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
Logger logger = Logger("Definitions", LoggerCategory::Core);
}  // namespace

void from_json(const nlohmann::json& j, ItemDefinition& def) {
    def.clean_name = j.value("clean_name", "");
    def.is_placeable = j.value("is_placeable", false);
    def.is_equipable = j.value("is_equipable", false);
    def.tooltip = j.value("tooltip", "");
    def.max_stack = static_cast<int>(j.value("max_stack", MAX_STACK));

    if (j.contains("tool_definition")) {
        const auto& tj = j["tool_definition"];

        std::vector<ItemType> allowed_items;
        for (const auto& i : tj.value("allowed_items", std::vector<std::string>{})) {
            allowed_items.push_back(nlohmann::json(i).get<ItemType>());
        }

        std::vector<CreatureType> allowed_creatures;
        for (const auto& c : tj.value("allowed_creatures", std::vector<std::string>{})) {
            if (c == "MAX_CREATURES") {
                for (int i = 0; i < static_cast<int>(CreatureType::COUNT); ++i) {
                    allowed_creatures.push_back(static_cast<CreatureType>(i));
                }
            } else {
                allowed_creatures.push_back(nlohmann::json(c).get<CreatureType>());
            }
        }

        def.tool_definition =
            std::make_unique<ToolDefinition>(tj.value("damage", 0), tj.value("range", 0.f),
                                             tj.value("cooldown_ms", 0.f), allowed_items, allowed_creatures);
    } else {
        def.tool_definition.reset();
    }

    if (j.contains("recipe")) {
        def.recipe.clear();
        for (const auto& r : j["recipe"]) {
            def.recipe.emplace_back(r["item"].get<ItemType>(), r["quantity"].get<int>());
        }
    }

    if (j.contains("sprite")) {
        const auto& s = j["sprite"];
        def.sprite.sheet = s.value("sheet", "items/drop_sprites");
        def.sprite.x = s.value("x", 0);
        def.sprite.y = s.value("y", 0);
        def.sprite.w = s.value("w", 32);
        def.sprite.h = s.value("h", 32);
    }
}

void from_json(const nlohmann::json& j, CreatureDefinition& def) {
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
        const float half_height = aabb_j.value("half_height", 0.f);
        const float half_width = aabb_j.value("half_width", 0.f);
        def.aabb = AABB(half_height, half_height, half_width, half_width);
    }

    if (j.contains("drops")) {
        def.drops.clear();
        for (const auto& d : j["drops"]) {
            def.drops.push_back(
                {d["item"].get<ItemType>(), d.value("min", 1), d.value("max", 1), d.value("chance", 1.0f)});
        }
    }

    const std::string ai_type = j.value("ai_type", "");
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

    const std::string prefix = j.value("texture_prefix", "");

    // Convert behavior enum to lowercase string for the folder path
    std::string path_part = nlohmann::json(def.behavior).get<std::string>();
    std::transform(path_part.begin(), path_part.end(), path_part.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    const std::string base_path = "creatures/" + path_part + "/" + prefix + "/";
    const int default_frames = j.value("frame_count", 4);

    if (j.contains("texture_rows")) {
        // Data-driven path: each animation state defined explicitly in JSON
        for (const auto& [state_str, info] : j["texture_rows"].items()) {
            const AnimationState state = nlohmann::json(state_str).get<AnimationState>();
            const std::string tex_path = info.contains("path") ? info.value("path", "") : base_path + prefix;
            const int row = info.value("row", 0);
            const int frames = info.value("frames", default_frames);
            def.textures[state] = {tex_path, row, frames};
        }
    } else {
        // Fallback: old strip-based path (single row, filename = animation name)
        def.textures[AnimationState::IDLE] = {base_path + "idle", 0, default_frames};
        def.textures[AnimationState::WALK] = {base_path + "idle", 0, default_frames};

        if (def.behavior == CreatureBehavior::NEUTRAL || def.behavior == CreatureBehavior::HOSTILE) {
            const std::string attack_anim = (ai_type == "mimic") ? "chew" : "attack";
            def.textures[AnimationState::ATTACK] = {base_path + attack_anim, 0, default_frames};
            def.textures[AnimationState::HURT] = {base_path + "hurt", 0, default_frames};
        }
    }
}

void load_item_definitions(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();

    for (auto& [key, val] : data.items()) {
        const ItemType type = json(key).get<ItemType>();

        // Validation check
        if (json(type).get<std::string>() != key) {
            logger.warn("Unknown item type in JSON: %s", key.c_str());
            continue;
        }

        from_json(val, item_definitions[static_cast<size_t>(type)]);
    }
}

void load_creature_definitions(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();

    for (auto& [key, val] : data.items()) {
        const CreatureType type = json(key).get<CreatureType>();

        // Validation check
        if (json(type).get<std::string>() != key) {
            logger.warn("Unknown creature type in JSON: %s", key.c_str());
            continue;
        }

        from_json(val, creature_definitions[static_cast<size_t>(type)]);
    }
}
