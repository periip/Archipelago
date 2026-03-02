#pragma once

#include <array>
#include <string_view>
#include <vector>

#include "components.hpp"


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
    POULTRY,
    BOSTON_CREAM_DOUGHNUT,
    PELT,
    SLIME_BALL,
    BONES,
    BLUE_MOON_WEED_FLOWER,
    MAP,
    MAX_ITEMS
};

constexpr size_t MAX_STACK = 64;


// The item required and the quantity required
typedef std::pair<ItemType, int> CraftingEntry;

// A tool is an item that has a Tool Definition
struct ToolDefinition {
    int damage;  // TODO(peyton): Differentiate damage on creatures & items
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
    std::string_view clean_name;
    // can the item be placed on the map
    bool is_placeable;
    // can the item be held in the player's hot-bar
    bool is_equipable;
    std::unique_ptr<ToolDefinition> tool_definition;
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
        nullptr,
        "A small twig found on the ground.",
        {},
        MAX_STACK,
    };

    items[PEBBLE] = ItemDefinition {
        "Pebble",
        true,
        false,
        nullptr,
        "A little rock, it glistens in the sunlight.",
        {},
        MAX_STACK,
    };
    
    items[LOG] = ItemDefinition {
        "Log",
        false,
        false,
        nullptr,
        "A sturdy, firm log, cut from the tree.",
        {},
        MAX_STACK,
    };

    items[SEASHELL] = ItemDefinition {
        "Seashell",
        true,
        false,
        nullptr,
        "She sells seashells by the seashore.",
        {},
        MAX_STACK,
    };

    // ================ Tools =============== //

    items[WOODEN_AXE] = ItemDefinition {
        "Wooden Axe",
        false,
        true,
        std::make_unique<ToolDefinition>(ToolDefinition{
            1,
            2.f,
            500.f,
            {LOG},
            {CreatureType::MAX_CREATURES}
        }),
        "A wooden axe, can cut down trees, eventually...",
        {{TWIG, 3}, {PEBBLE, 5}},
        1,
    };

    items[SHELL_SWORD] = ItemDefinition {
        "Shell Sword",
        false,
        true,
        std::make_unique<ToolDefinition>(ToolDefinition{
            1,
            3.f,
            250.f,
            {},
            {CreatureType::MAX_CREATURES}
        }),
        "A sword crafted from sharpened shells.",
        {{LOG, 2}, {SEASHELL, 4}, {TWIG, 2}},
        1,
    };

    items[BONE_SWORD] = ItemDefinition {
        "Bone Sword",
        false,
        true,
        std::make_unique<ToolDefinition>(ToolDefinition{
            2,
            5.f,
            250.f,
            {},
            {CreatureType::MAX_CREATURES}
        }),
        "A sword crafted from sharpened bones.",
        {{BONES, 2}, {SHELL_SWORD, 1}},
        1,
    };

    items[SLEEPING_BAG] = ItemDefinition {
        "Sleeping bag",
        true,
        false,
        nullptr,
        "A sleeping bag that let you pass time.",
        {{FEATHERS, 10}, {PELT, 2}},
        1,
    };

    // ================ Drops =============== //
    items[RABBIT_FOOT] = ItemDefinition {
        "Rabbit Foot",
        false,
        false,
        nullptr,
        "A lucky rabbit foot, it brings good fortune.",
        {},
        MAX_STACK,
    };

    items[RABBIT_MEAT] = ItemDefinition {
        "Rabbit Meat",
        false,
        false,
        nullptr,
        "Rabbit meat, it's a little gamey but it'll do in a pinch.",
        {},
        MAX_STACK,
    };

    items[WINGS] = ItemDefinition {
        "Wings",
        false,
        false,
        nullptr,
        "A pair of wings, they look like they could still fly.",
        {},
        MAX_STACK,
    };

    items[BEEF] = ItemDefinition {
        "Beef",
        false,
        false,
        nullptr,
        "Beef, medium rare or bust.",
        {},
        MAX_STACK,
    };

    items[LEATHER] = ItemDefinition {
        "Leather",
        false,
        false,
        nullptr,
        "Leather, fancyy",
        {},
        MAX_STACK,
    };

    items[FEATHERS] = ItemDefinition {
        "Feathers",
        false,
        false,
        nullptr,
        "A handful of feathers, they tickle when you hold them.",
        {},
        MAX_STACK,
    };

    items[POULTRY] = ItemDefinition {
        "Chicken",
        false,
        false,
        nullptr,
        "Chicken, it's clucking delicious.",
        {},
        MAX_STACK,
    };

    items[BOSTON_CREAM_DOUGHNUT] = ItemDefinition {
        "Boston Cream Doughnut",
        false,
        false,
        nullptr,
        "A Boston Cream Doughnut, its chocolate glaze isn't stuck on the bag",
        {},
        MAX_STACK,
    };

    items[PELT] = ItemDefinition {
        "Pelt",
        false,
        false,
        nullptr,
        "A pelt, it's soft and warm to the touch.",
        {},
        MAX_STACK,
    };

    items[SLIME_BALL] = ItemDefinition {
        "Slime Ball",
        false,
        false,
        nullptr,
        "Squish squash bish bosh",
        {},
        MAX_STACK,
    };

    items[BONES] = ItemDefinition {
        "Bones",
        false,
        false,
        nullptr,
        "A bone",
        {},
        MAX_STACK,
    };

    items[BLUE_MOON_WEED_FLOWER] = ItemDefinition {
        "Blue Moon Weed Flower",
        false,
        false,
        nullptr,
        "Himmel's Heart",
        {},
        MAX_STACK,
    };

    items[MAP] = ItemDefinition {
        "Map",
        false,
        false,
        nullptr,
        "A tattered map of the archipelago",
        {},
        1,
    };

    // clang-format on

    return items;
}();
