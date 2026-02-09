#pragma once

#include "core/ecs/components.hpp"
#include "ecs/entity.hpp"
#include "logger.hpp"

class GlobalPlayer {
    Logger logger;
    Entity _entity;

public:
    Entity entity();
    void initialize();

    /**
     * Getters for player components, these are not cached as they can change
     * location in memory.
     * @return The component attached to the player
     */
    Motion& motion() const;
    Inventory& inventory() const;

    /**
     * Checks if the player can craft the item
     * @param item_type The type of the item to check
     * @return true if the player can craft it, false otherwise
     */
    bool can_craft(ItemType type) const;

    /**
     * Attempts to craft the item
     * @param type The type of the item to craft
     * @return true if crafted, false otherwise
     */
    bool craft_item(ItemType type);

    /**
     * Attempts to remove amount of type items from the players inventory
     * Will not remove if the player does not have at least amount of the item
     * @param type The type of the item to remove
     * @param amount The number of items to remove
     * @return true if the items were removed, false otherwise
     */
    bool remove_items(ItemType type, int amount) const;

    /**
     * Attempts to add an item to the players inventory
     * Will not add if the player has no free space
     * @param type The type of the item to add
     * @param amount The amount of items to add
     * @return true if the item was added, false otherwise
     */
    bool add_items(ItemType type, int amount);

    static constexpr float MAX_VELOCITY = 59.f;
    static constexpr vec2 WORLD_SPAWN = {512.f, 350.f};
    static constexpr size_t INVENTORY_SIZE = 10;
};

extern GlobalPlayer g_player;
