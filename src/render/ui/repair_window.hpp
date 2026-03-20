#pragma once

#include <optional>

#include "base_window.hpp"
#include "core/ecs/registry.hpp"

class RepairWindow : public BaseWindow {
public:
    void initialize() override;
    void draw_contents() override;

    // Called each frame by RepairSystem based on proximity.
    void set_target(std::optional<Entity> entity);

private:
    void draw_repair_panel(Entity entity);

    std::optional<Entity> target_entity;
};
