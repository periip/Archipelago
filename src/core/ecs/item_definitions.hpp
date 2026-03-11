#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include "components.hpp"

constexpr size_t MAX_STACK = 64;

// The item required and the quantity required
typedef std::pair<ItemType, int> CraftingEntry;

struct ItemSpriteInfo {
    std::string sheet;
    int x = 0;
    int y = 0;
    int w = 32;
    int h = 32;
};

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

// An item is something that can go inside the players inventory
struct ItemDefinition {
    // display name for UI/logging
    std::string clean_name;
    // can the item be placed on the map
    bool is_placeable;
    // can the item be held in the player's hot-bar
    bool is_equipable;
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
    ItemSpriteInfo sprite;
};

// Lookup table for items and their definitions
extern std::array<ItemDefinition, static_cast<size_t>(ItemType::COUNT)> item_definitions;

void load_item_definitions(const std::string& path);
