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
    BONE_SWORD,
    SLEEPING_BAG,
    RABBIT_FOOT,
    RABBIT_MEAT,
    WINGS,
    BEEF,
    LEATHER,
    FEATHERS,
    CHICKEN,
    BOSTON_CREAM_DOUGHNUT,
    PELT,
    SLIME_BALL,
    BONES,
    BLUE_MOON_WEED_FLOWER,
    MAP,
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
    // name of the texture icon to use for this item
    std::string texture_name;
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
        MAX_STACK,
        "twig"
    };

    items[PEBBLE] = ItemDefinition {
        "Pebble",
        true,
        false,
        "A little rock, it glistens in the sunlight.",
        {},
        MAX_STACK,
        "pebble"
    };
    
    items[LOG] = ItemDefinition {
        "Log",
        false,
        false,
        "A sturdy, firm log, cut from the tree.",
        {},
        MAX_STACK,
        ""
    };

    items[SEASHELL] = ItemDefinition {
        "Seashell",
        true,
        false,
        "She sells seashells by the seashore.",
        {},
        MAX_STACK,
        "seashell"
    };

    // ================ Tools =============== //

    items[WOODEN_AXE] = ItemDefinition {
        "Wooden Axe",
        false,
        true,
        "A wooden axe, can cut down trees, eventually...",
        {{TWIG, 3}, {PEBBLE, 5}},
        1,
        "icons/tool/wooden_axe"
    };

    items[SHELL_SWORD] = ItemDefinition {
        "Shell Sword",
        false,
        true,
        "A sword crafted from sharpened shells.",
        {{LOG, 2}, {SEASHELL, 4}, {TWIG, 2}},
        1,
        "icons/tool/shell_sword"
    };

    items[BONE_SWORD] = ItemDefinition {
        "Bone Sword",
        false,
        true,
        "A sword crafted from sharpened bones.",
        {{BONES, 2}, {SHELL_SWORD, 1}},
        1,
        "icons/tool/bone_sword"
    };

    items[SLEEPING_BAG] = ItemDefinition {
        "Sleeping bag",
        true,
        false,
        "A sleeping bag that let you pass time.",
        {{FEATHERS, 10}, {PELT, 2}},
        1,
        ""
    };

    // ================ Drops =============== //
    items[RABBIT_FOOT] = ItemDefinition {
        "Rabbit Foot",
        false,
        false,
        "A lucky rabbit foot, it brings good fortune.",
        {},
        MAX_STACK,
        ""
    };

    items[RABBIT_MEAT] = ItemDefinition {
        "Rabbit Meat",
        false,
        false,
        "Rabbit meat, it's a little gamey but it'll do in a pinch.",
        {},
        MAX_STACK,
        ""
    };

    items[WINGS] = ItemDefinition {
        "Wings",
        false,
        false,
        "A pair of wings, they look like they could still fly.",
        {},
        MAX_STACK,
        ""
    };

    items[BEEF] = ItemDefinition {
        "Beef",
        false,
        false,
        "Beef, medium rare or bust.",
        {},
        MAX_STACK,
        ""
    };

    items[LEATHER] = ItemDefinition {
        "Leather",
        false,
        false,
        "Leather, fancyy",
        {},
        MAX_STACK,
        ""
    };

    items[FEATHERS] = ItemDefinition {
        "Feathers",
        false,
        false,
        "A handful of feathers, they tickle when you hold them.",
        {},
        MAX_STACK,
        ""
    };

    items[CHICKEN] = ItemDefinition {
        "Chicken",
        false,
        false,
        "Chicken, it's clucking delicious.",
        {},
        MAX_STACK,
        ""
    };

    items[BOSTON_CREAM_DOUGHNUT] = ItemDefinition {
        "Boston Cream Doughnut",
        false,
        false,
        "A Boston Cream Doughnut, its chocolate glaze isn't stuck on the bag",
        {},
        MAX_STACK,
        ""
    };

    items[PELT] = ItemDefinition {
        "Pelt",
        false,
        false,
        "A pelt, it's soft and warm to the touch.",
        {},
        MAX_STACK,
        ""
    };

    items[SLIME_BALL] = ItemDefinition {
        "Slime Ball",
        false,
        false,
        "Squish squash bish bosh",
        {},
        MAX_STACK,
        ""
    };

    items[BONES] = ItemDefinition {
        "Bones",
        false,
        false,
        "A bone",
        {},
        MAX_STACK,
        ""
    };

    items[BLUE_MOON_WEED_FLOWER] = ItemDefinition {
        "Blue Moon Weed Flower",
        false,
        false,
        "Himmel's Heart",
        {},
        MAX_STACK,
        ""
    };

    items[MAP] = ItemDefinition {
        "Map",
        false,
        false,
        "A tattered map of the archipelago",
        {},
        1,
        ""
    };

    // clang-format on

    return items;
}();
