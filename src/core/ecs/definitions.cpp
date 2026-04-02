#include "core/config.hpp"
#include "core/logger.hpp"
#include "creature_definitions.hpp"
#include "cutscene_definitions.hpp"
#include "item_definitions.hpp"
#include "particle_definitions.hpp"
#include "serialization.hpp"
#include "systems/creatures/behaviour_tree_ai.hpp"

using json = nlohmann::json;

// Global instances

std::vector<NoteDefinition> note_definitions;  // grows dynamically
std::unordered_map<std::string, ItemDefinition> item_definitions;
std::unordered_map<std::string, CreatureDefinition> creature_definitions;
std::unordered_map<std::string, CutsceneDefinition> cutscene_definitions;
std::unordered_map<std::string, ParticleDefinition> particle_definitions;
std::unordered_map<std::string, std::vector<CraftingEntry>> REPAIR_REQS;
std::unordered_map<std::string, std::vector<ItemType>> REPAIR_PREREQS;

// Copy constructors and assignment operators for deep copying unique_ptrs
ItemDefinition::ItemDefinition(const ItemDefinition& other) :
    clean_name(other.clean_name),
    is_placeable(other.is_placeable),
    is_equipable(other.is_equipable),
    is_resource_node(other.is_resource_node),
    contact_damage(other.contact_damage),
    is_consumable(other.is_consumable),
    consume_config(other.consume_config),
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
        is_resource_node = other.is_resource_node;
        contact_damage = other.contact_damage;
        is_consumable = other.is_consumable;
        consume_config = other.consume_config;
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
        scale = other.scale;
        anim_interval = other.anim_interval;
        aabb = other.aabb;
        drops = other.drops;
        textures = other.textures;
    }
    return *this;
}

ParticleDefinition::ParticleDefinition(const ParticleDefinition& other) = default;

ParticleDefinition& ParticleDefinition::operator=(const ParticleDefinition& other) = default;

namespace {
Logger logger = Logger("Definitions", LoggerCategory::Core);
}  // namespace

void load_item_definitions(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();
    item_definitions.clear();

    for (auto& [key, val] : data.items()) {
        ItemDefinition& def = item_definitions[key];
        from_json(val, def);
    }
}

void load_creature_definitions(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();
    creature_definitions.clear();

    for (auto& [key, val] : data.items()) {
        CreatureDefinition& def = creature_definitions[key];
        from_json(val, def);
    }
}

void load_particle_definitions(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();
    particle_definitions.clear();

    for (auto& [key, val] : data.items()) {
        ParticleDefinition& def = particle_definitions[key];
        from_json(val, def);
        if (def.type.empty()) {
            def.type = key;
        }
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

void load_repair_reqs(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();
    REPAIR_REQS.clear();

    for (const auto& [key, val] : data.items()) {
        std::vector<CraftingEntry> repair_cost = {};
        std::vector<ItemType> prereqs = {};
        for (const auto& [mat, cost] : val["Materials"].items()) {
            repair_cost.emplace_back(mat, cost);
        }
        for (const auto& prereq : val["Prereqs"]) {
            prereqs.push_back(prereq);
        }
        REPAIR_REQS[key] = repair_cost;
        REPAIR_PREREQS[key] = prereqs;
    }
}

void load_cutscene_definitions(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();
    cutscene_definitions.clear();

    for (const auto& val : data["CUTSCENES"]) {
        CutsceneDefinition def;
        def.name = val["name"].get<std::string>();
        def.on_complete_music_id = val.value("on_complete_music_id", "");
        def.on_complete_music_volume = val.value("on_complete_music_volume", 1.f);
        def.finished = false;

        for (const auto& panel : val["panels"]) {
            CutscenePanelDefinition p;
            p.image_id = panel.value("image_id", "");
            p.subtitle = panel.value("subtitle", "");
            p.music_id = panel.value("music_id", "");
            p.music_volume = panel.value("music_volume", 1.f);
            p.music_loop = panel.value("music_loop", true);
            p.duration_ms = panel.value("duration_ms", 3000.f);
            p.fade_transition = panel.value("fade_transition", true);
            p.fade_duration_ms = panel.value("fade_duration_ms", 500.f);
            def.panels.push_back(p);
        }

        cutscene_definitions[def.name] = def;
    }
}
