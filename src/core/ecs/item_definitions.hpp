#pragma once

#include <array>
#include <string>
#include <unordered_map>
#include <vector>

// The item required and the quantity required
typedef std::pair<std::string, int> CraftingEntry;

constexpr size_t MAX_STACK = 64;

// An item is something that can go inside the players inventory
struct ItemDefinition {
    // can the item be placed on the map
    bool is_placeable;
    // can the item be held in the player's hot-bar
    bool is_equipable;
    // how many of this item can live in the players inventory
    int max_stack = MAX_STACK;
    // list of items and quantities needed to craft this item, if empty the item
    // is not craftable
    std::vector<CraftingEntry> recipe;
};

enum ItemType { TWIG, PEBBLE, MAX_ITEMS };

inline const char* item_type_to_str(const ItemType e) {
    switch (e) {
        case TWIG:
            return "TWIG";
        case PEBBLE:
            return "PEBBLE";
        case MAX_ITEMS:
            return "MAX_ITEMS";
        default:
            return "unknown";
    }
}

// Lookup table for items and their definitions
const ItemDefinition items[MAX_ITEMS]{[TWIG] = ItemDefinition{true, false},
                                      [PEBBLE] = ItemDefinition{true, false}};
