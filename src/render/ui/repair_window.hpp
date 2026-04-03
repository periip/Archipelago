#pragma once

#include "core/ecs/registry.hpp"

class RepairWindow {
public:
    void draw_contents();

    void draw_prereq(const ItemType& item_type, const bool player_has);

    void set_target(std::optional<Entity> entity);

    vec2 world_to_screen(const vec2& world_pos);

private:
    void draw_repair_panel(Entity entity);

    std::optional<Entity> target_entity;
};
