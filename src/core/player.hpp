#pragma once

#include <glm/mat4x4.hpp>

#include "core/ecs/components.hpp"
#include "ecs/entity.hpp"
#include "ecs/item_definitions.hpp"
#include "logger.hpp"

using glm::mat4;

class GlobalPlayer {
    Logger logger;
    // Vertical world span for the orthographic camera.
    // Horizontal span is derived from this and the current aspect ratio (Hor+).
    float _vfov;
    vec2 world_spawn = {512.f, 500.f};  // default spawn
    vec2 respawn_loc = world_spawn;     // where player respawns on death
    Entity coordinates_text_entity;
    bool is_dead = false;
    float death_elapsed_ms = 0.f;
    float death_respawn_delay_ms = 1500.f;

public:
    Entity entity();

    void initialize();

    Entity _entity;
    // a set that stores the player's has seen items (unique item)
    std::unordered_set<ItemType> has_seen;
    // a set that stores the player's available recipes (unique recipe)
    std::unordered_set<ItemType> available_recipe;
    // this gets append when add_items() is successful
    std::vector<ItemType> equipable_slots;
    // Equipped items up to num_hotbar_slots
    std::vector<ItemType> equipped_items;

    // for player's notes inventory
    std::vector<std::string> collected_notes;

    // Determines which reigions of the map the player is currently in
    // TODO(Blake): The code for this only handles the maze region it should handle any
    std::unordered_map<std::string, bool> is_in_region;

    bool in_region(const std::string& region_name) const;

    bool add_note(const std::string& note_name);
    bool has_note(const std::string& note_name) const;

    // Active hotbar slot index (0-2).
    int active_hotbar_slot = 0;

    // player control
    glm::vec2 last_direction{0.f, 1.f};
    float attack_cooldown_ms = 0.f;

    std::string idle_path = "character/character_orange";
    std::string walk_path = "character/character_orange_walking";
    std::string death_path = "character/character_dead";

    /**
     * Getters for player components, these are not cached as they can change

     * location in memory.
     * @return The component attached to the player
     */
    Transform& transform() const;
    Motion& motion() const;
    Sprite& sprite() const;
    Health& health() const;
    Vitals& vitals() const;
    Inventory& inventory() const;
    AABB& bounding_box() const;
    float fov() const;

    /**
     * @brief Get the view matrix based on the position of the player.
     *
     * @return mat4 The view matrix
     */
    mat3 get_view_matrix();
    /**
     * @brief Get the orthgraphic camera matrix based on the aspect ratio
     *
     * @param aspect_ratio
     * @return mat4 The projection matrix
     */
    mat4 get_projection_matrix(float aspect_ratio);

    /**
     * Checks if the player can craft the item
     * @param item_type The type of the item to check
     * @return true if the player can craft it, false otherwise
     */
    bool can_craft(const ItemType& type) const;

    /**
     * Attempts to craft the item
     * @param type The type of the item to craft
     * @return true if crafted, false otherwise
     */
    bool craft_item(const ItemType& type);

    /**
     * Attempts to remove amount of type items from the players inventory
     * Will not remove if the player does not have at least amount of the item
     * @param type The type of the item to remove
     * @param amount The number of items to remove
     * @return true if the items were removed, false otherwise
     */
    bool remove_items(const ItemType& type, int amount) const;

    /**
     * Attempts to add an item to the players inventory
     * Will not add if the player has no free space
     * @param type The type of the item to add
     * @param amount The amount of items to add
     * @return true if the item was added, false otherwise
     */
    bool add_items(const ItemType& type, int amount);

    /**
     * @brief Consumes one item of given type and applies its effects (restoring hunger/thirst/hp).
     * @param type The item type to consume
     * @return true if item was consumed successfully, false otherwise
     */
    bool consume_item(const ItemType& type);

    /**
     * @brief Equips an item of given type to an available hotbar slot.
     * @param type The item type to equip
     * @return true if item was equipped successfully, false otherwise
     */
    bool equip_item(const ItemType& type);

    /**
     * Checks if a player has a given item in their inventory
     * @param type The type of the item to check
     * @return true if the item is in their inventory, false otherwise
     */
    bool has_items(const ItemType& type) const;

    /**
     * @brief Checks if the player's inventory has a consumable item
     * @return true if the player has a consumable item, false otherwise
     */
    bool has_consumable() const;

    /**
     * Checks if the currently active hotbar slot is holding this item.
     * @param type The item type to
     * test.
     * @return true if active slot contains type, false otherwise.
     */
    bool is_holding_item(const ItemType& type) const;

    /**
     * Returns a pointer to the players active hotbar ItemType or nullptr if they are holding nothing or the active slot
     * is out of bounds.
     */
    const ItemType* active_hotbar_item() const;

    /**
     * Handles the players death.
     * Plays the death animation and shows the death screen.
     */
    void on_death();
    void respawn();
    bool dead() const;
    void tick_death(float dt);
    bool can_respawn() const;
    void set_death_respawn_delay_ms(float delay_ms);
    float get_death_elapsed_ms() const;
    float get_death_respawn_delay_ms() const;
    void age_up();
    std::string get_walk_path() const;
    std::string get_idle_path() const;
    std::string get_death_path() const;

    vec2 get_world_spawn();
    vec2 get_respawn_loc();

    static constexpr int MAX_HP = 10;
    static constexpr int MAX_HUNGER = 10;
    static constexpr int MAX_THIRST = 10;
    static constexpr int STARTING_HP = 7;
    static constexpr int STARTING_HUNGER = 2;
    static constexpr int STARTING_THIRST = 2;
    static constexpr int STARTING_HOTBAR_SLOTS = 3;
    static constexpr int MAX_HOTBAR_SLOTS = 6;
    int num_hotbar_slots = 3;
    bool can_sprint;

    void set_num_hotbar_slots(int n) {
        num_hotbar_slots = std::clamp(n, 1, MAX_HOTBAR_SLOTS);
    }

#if ARCHI_DEBUG
    static constexpr float MAX_VELOCITY = 150.f;
#else
    static constexpr float MAX_VELOCITY = 70.f;
#endif
    // Cap Hor+ expansion (at ultra-wide) so you can't just keep increasing horizontal vision.
    static constexpr float MAX_CAMERA_ASPECT_RATIO = 32.f / 9.f;
    static constexpr size_t INVENTORY_SIZE = 64;
    const float _FOV = 256.f;

    static constexpr float FOOTSTEP_VELOCITY_THRESHOLD = 40.f;

    // reset the player
    void reset();
};

extern GlobalPlayer g_player;
