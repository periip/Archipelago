#pragma once

#include <algorithm>
#include <vector>

#include "../core/ecs/registry.hpp"
#include "game_system.hpp"
#include "player_control_system.hpp"

class HUDSystem final : public GameSystem<HUDSystem> {
    // they need Sprite and Transform
    std::vector<Entity> heart_entities;
    int last_hp = 0;

    // Hotbar slot entities
    std::vector<Entity> slot_entities;
    // selected slot highlight entity
    Entity highlight_entity;
    bool highlight_active = false;

    void update_hearts(int hp);
    void update_slots();
    void update_highlight(int active_slot);

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
