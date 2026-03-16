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
std::vector<NoteDefinition> note_definitions;  // grows dynamically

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

void load_note_definitions(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();

    for (const auto& val : data["NOTES"]) {
        NoteDefinition def;
        def.name = val["name"].get<std::string>();
        def.texture = val["texture"].get<std::string>();
        def.description = val["description"].get<std::string>();
        note_definitions.push_back(def);
    }
}
