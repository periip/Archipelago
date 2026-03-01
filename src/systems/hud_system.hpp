#pragma once

#include <algorithm>
#include <vector>

#include "../core/ecs/item_definitions.hpp"
#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "../core/world_time.hpp"
#include "../ext/imgui/imgui.h"
#include "game_system.hpp"
#include "player_control_system.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "systems/render_system.hpp"
#include "systems/time_system.hpp"

class HUDSystem final : public GameSystem<HUDSystem> {
    // they need Sprite and Transform
    std::vector<Entity> heart_entities;
    int last_hp = 0;

    // Hotbar slot entities
    std::vector<Entity> slot_entities;
    // Item sprite entities inside each slot
    std::vector<Entity> slot_item_entities;
    // Track the last slots size to detect when a new tool is crafted
    int last_slots_size = 0;
    // selected slot highlight entity
    Entity highlight_entity;
    bool highlight_active = false;

    void update_hearts(int hp);
    void update_slots();
    void update_slot_items();
    void update_highlight(int active_slot);

    static std::string get_sprite_name(ItemType type);
    static std::string tide_to_string(TideState tide);

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;

    /**
     * @brief Renders the time and tide HUD using ImGui.
     * Must be called within an active ImGui frame (between NewFrame and Render).
     */
    void draw_time_hud() const;
};
