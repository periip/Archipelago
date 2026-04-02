#pragma once

#include <array>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "components.hpp"

constexpr size_t MAX_STACK = 64;

// A tool is an item that has a Tool Definition
struct ToolDefinition {
    int damage;
    float range;
    float cooldown_ms;
    std::vector<ItemType> allowed_items;
    std::vector<CreatureType> allowed_creatures;

    ToolDefinition(const int a_damage, const float a_range, const float a_cooldown_ms,
                   const std::vector<ItemType>& a_allowed_items, const std::vector<CreatureType>& a_allowed_creatures) :
        damage(a_damage),
        range(a_range),
        cooldown_ms(a_cooldown_ms),
        allowed_items(a_allowed_items),
        allowed_creatures(a_allowed_creatures) {}
};

struct ConsumeConfig {
    int hunger = 0;
    int thirst = 0;
    int hp = 0;
};

// An item is something that can go inside the players inventory
struct ItemDefinition {
    // display name for UI/logging
    std::string clean_name;
    // can the item be placed on the map
    bool is_placeable = false;
    // can the item be held in the player's hot-bar
    bool is_equipable = false;
    // is this item a resource node
    bool is_resource_node = false;
    // damage dealt to the player on contact (0 = no contact damage)
    int contact_damage = 0;
    // can the item be consumed (i.e. to restore hunger/thirst/hp)
    bool is_consumable = false;
    // if the item is important to the gameplay
    bool is_important = false;
    // what does the item restore when consumed
    ConsumeConfig consume_config;

    std::unique_ptr<ToolDefinition> tool_definition;
    // optional tooltip to include with this item
    std::string tooltip;
    // list of items and quantities needed to craft this item, if empty the item
    // is not craftable
    std::vector<CraftingEntry> recipe;
    // how many of this item can live in a single stack of the players inventory
    int max_stack = MAX_STACK;

    ItemDefinition() = default;
    ItemDefinition(const ItemDefinition& other);
    ItemDefinition& operator=(const ItemDefinition& other);
};

struct NoteDefinition {
    std::string name;     // e.g. "music puzzle note"
    std::string texture;  // path to the texture e.g. "note/music_puzzle_note"
    std::string description;
};

// Lookup table for items and their definitions
extern std::unordered_map<std::string, ItemDefinition> item_definitions;

void load_item_definitions(const std::string& path);

// Lookup table for notes and their definitions
extern std::vector<NoteDefinition> note_definitions;

void load_note_definitions(const std::string& path);

extern std::unordered_map<std::string, std::vector<CraftingEntry>> REPAIR_REQS;
extern std::unordered_map<std::string, std::vector<ItemType>> REPAIR_PREREQS;

void load_repair_reqs(const std::string& path);
