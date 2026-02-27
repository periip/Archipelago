#pragma once

#include <algorithm>
#include <vector>

#include "../core/ecs/registry.hpp"
#include "game_system.hpp"

class HUDSystem final : public GameSystem<HUDSystem> {
    // they need Sprite and Transform
    std::vector<Entity> heart_entities;
    int last_hp = 0;

    void update_hearts(int hp);

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
