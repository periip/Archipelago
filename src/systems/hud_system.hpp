#pragma once

#include <vector>

#include "../core/ecs/item_definitions.hpp"
#include "../core/player.hpp"
#include "../core/world_time.hpp"
#include "game_system.hpp"

// Hotbar layout constants
namespace HotbarLayout  {
    static constexpr float SLOT_SPACING = 85.f;       // px between slots
    constexpr float SLOT_MARGIN_Y = 10.f;      // px from bottom
    constexpr float SLOT_SCALE = 5.5f;         // outer frame scale
    constexpr float HIGHLIGHT_SCALE = 4.75f;   // inner highlight frame scale
    constexpr float HIGHLIGHT_Y_OFFSET = 6.f;  // shift highlight up to center it
    constexpr float HEART_Y = 0.f;             // px NOT from bottom!
    constexpr float HEART_SPACING = 25.f;      // px between hearts
    constexpr float HEART_SCALE = 3.f;         // heart scale
    constexpr float HUNGER_Y = 45.f;           // px NOT from bottom!
    constexpr float HUNGER_SPACING = 25.f;     // px between hunger
    constexpr float HUNGER_SCALE = 3.f;        // hunger scale
    constexpr float THIRST_Y = 75.f;           // px NOT from bottom!
    constexpr float THIRST_SPACING = 25.f;     // px between thrist
    constexpr float THIRST_SCALE = 3.f;        // thirst scale
    constexpr float ITEM_SCALE = 4.f;          // item sprite scale inside slot (need to change this number after Blake)
    constexpr float ITEM_Y_OFFSET = 12.f;      // px from slot bottom
}  // namespace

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
    int last_num_hotbar_slots = 3;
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
