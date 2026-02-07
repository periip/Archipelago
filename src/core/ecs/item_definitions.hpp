#pragma once

#include <array>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

// The item required and the quantity required
typedef std::pair<std::string, int> CraftingEntry;

constexpr size_t MAX_STACK = 64;

// An item is something that can go inside the players inventory
struct ItemDefinition {
    // display name for UI/logging
    std::string_view clean_name;
    // can the item be placed on the map
    bool is_placeable;
    // can the item be held in the player's hot-bar
    bool is_equipable;
    // optional tooltip to include with this item
    std::string_view tooltip;
    // list of items and quantities needed to craft this item, if empty the item
    // is not craftable
    std::vector<CraftingEntry> recipe;
    // how many of this item can live in a single stack of the players inventory
    int max_stack = MAX_STACK;
};

enum ItemType { TWIG, PEBBLE, MAX_ITEMS };

// Lookup table for items and their definitions, this should always be
// referenced as a const ItemDefinition&
// clang-format off
const ItemDefinition item_definitions[MAX_ITEMS]{
    [TWIG] = ItemDefinition{
        .clean_name = "Twig",
        .is_placeable = true,
        .is_equipable = false,
        .tooltip = "A small twig found on the ground."
    },
    [PEBBLE] = ItemDefinition{
        .clean_name = "Pebble",
        .is_placeable = true,
        .is_equipable = false,
        .tooltip = "A little rock, it glistens in the sunlight."
    }
};
// clang-format on
