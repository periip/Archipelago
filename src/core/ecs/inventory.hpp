#pragma once

#include <array>
#include <string>
#include <unordered_map>
#include <vector>

// The item required and the quantity required
typedef std::pair<std::string, int> CraftingEntry;

constexpr size_t MAX_STACK = 64;

// An item is something that can go inside the players inventory
struct Item {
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

// Lookup table for items and their definitions
constexpr std::array<Item, MAX_ITEMS> items{
    [TWIG] = Item{false, false}, [PEBBLE] = Item{false, false}};

// inventory holds items and amounts
struct Inventory {
    std::unordered_map<ItemType, int> items;
};
