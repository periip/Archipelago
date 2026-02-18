#pragma once

#include <array>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

constexpr size_t MAX_STACK = 64;

enum ItemType {
    TWIG,
    PEBBLE,
    LOG,
    SEASHELL,
    WOODEN_AXE,
    SHELL_SWORD,
    RABBIT_FOOT,
    RABBIT_MEAT,
    WINGS,
    BEEF,
    LEATHER,
    FEATHERS,
    CHICKEN,
    DOUGHNUT,
    PELT,
    SLIME_BALL,
    BONES,
    BLUE_MOON_WEED_FLOWER,
    MAX_ITEMS
};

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
        "Twig",
        true,
        false,
        "A small twig found on the ground.",
        {},
        MAX_STACK
    };

    items[PEBBLE] = ItemDefinition {
        "Pebble",
        true,
        false,
        "A little rock, it glistens in the sunlight.",
        {},
        MAX_STACK
    };
    
    items[LOG] = ItemDefinition {
        "Log",
        false,
        false,
        "A sturdy, firm log, cut from the tree.",
        {},
        MAX_STACK
    };

    items[SEASHELL] = ItemDefinition {
        "Seashell",
        true,
        false,
        "She sells seashells by the seashore.",
        {},
        MAX_STACK
    };

    // ================ Tools =============== //

    items[WOODEN_AXE] = ItemDefinition {
        "Wooden Axe",
        false,
        true,
        "A wooden axe, can cut down trees, eventually...",
        {{TWIG, 2}, {PEBBLE, 5}},
        1
    };

    items[SHELL_SWORD] = ItemDefinition {
        "Shell Sword",
        false,
        true,
        "A sword crafted from sharpened shells.",
        {{LOG, 2}, {SEASHELL, 1}},
        1
    };
    // clang-format on

    return items;
}();
