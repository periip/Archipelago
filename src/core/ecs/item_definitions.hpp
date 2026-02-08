#pragma once

#include <array>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

constexpr size_t MAX_STACK = 64;

enum ItemType { TWIG, PEBBLE, LOG, SEASHELL, WOODEN_AXE, MAX_ITEMS };

// The item required and the quantity required
typedef std::pair<ItemType, int> CraftingEntry;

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

// Lookup table for items and their definitions, this should always be
// referenced as a const ItemDefinition&
inline const std::array<ItemDefinition, MAX_ITEMS> item_definitions = [] {
    std::array<ItemDefinition, MAX_ITEMS> items{};
    // clang-format off
    // ================ Collectables =============== //

    items[TWIG] = ItemDefinition {
        .clean_name = "Twig",
        .is_placeable = true,
        .is_equipable = false,
        .tooltip = "A small twig found on the ground."
    };

    items[PEBBLE] = ItemDefinition {
        .clean_name = "Pebble",
        .is_placeable = true,
        .is_equipable = false,
        .tooltip = "A little rock, it glistens in the sunlight."
    };
    
    items[LOG] = ItemDefinition {
        .clean_name = "Log",
        .is_placeable = false,
        .is_equipable = false,
        .tooltip = "A sturdy, firm log, cut from the tree."
    };

    items[SEASHELL] = ItemDefinition {
        .clean_name = "Seashell",
        .is_placeable = true,
        .is_equipable = false,
        .tooltip = "She sells seashells by the seashore."
    };

    // ================ Tools =============== //

    items[WOODEN_AXE] = ItemDefinition {
        .clean_name = "Wooden Axe",
        .is_placeable = false,
        .is_equipable = true,
        .tooltip = "A wooden axe, can cut down trees, eventually...",
        .recipe = {{TWIG, 2}, {PEBBLE, 5}},
        .max_stack = 1
    };
    // clang-format on

    return items;
}();
