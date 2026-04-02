#pragma once

#include <vector>

#include "../core/ecs/item_definitions.hpp"
#include "../core/player.hpp"
#include "../core/world_time.hpp"
#include "game_system.hpp"

class HUDSystem final : public GameSystem<HUDSystem> {
    // they need Sprite and Transform
    std::vector<Entity> heart_entities;
    std::vector<Entity> hunger_entities;
    std::vector<Entity> thirst_entities;
    int last_hp = 0;
    int last_hunger = 0;
    int last_thirst = 0;

    // Hotbar slot entities
    std::vector<Entity> slot_entities;
    // Item sprite entities inside each slot
    std::vector<Entity> slot_item_entities;
    // Track the last slots size to detect when a new tool is crafted
    int last_slots_size = 0;
    // Track the last max slots size to detect if more slots are added
    std::vector<ItemType> previous_equipped_items;

    // selected slot highlight entity
    Entity highlight_entity;
    bool highlight_active = false;
    int last_active_slot = -1;

    int resize_listener_id = -1;
    int window_width = 0;
    int window_height = 0;

    void update_entities(int current, int max, const std::string& resource_name, float x_pos, float y_pos, int spacing,
                         int scale, std::vector<Entity>& entities, bool centered = false, bool from_bottom = true,
                         bool from_right = false);
    void update_hearts(int hp);
    void update_hunger(int hunger);
    void update_thirst(int thirst);
    void update_slots();
    void update_slot_items();
    void update_highlight(int active_slot);
    void on_window_resize(int width, int height);

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
    ~HUDSystem() override;

    /**
     * @brief Renders the time and tide HUD using ImGui.
     * Must be called within an active ImGui frame (between NewFrame and Render).
     */
    void draw_time_hud() const;
    void set_visible(bool visible);
};
