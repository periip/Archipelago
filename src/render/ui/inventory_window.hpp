#pragma once

#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "base_window.hpp"
#include "core/ecs/components.hpp"

class InventoryWindow final : public BaseWindow {
    struct ResourceItem {
        ItemType type;
        std::string_view name;
        int count = 0;
        std::string_view tooltip;
        std::string item_texture;
    };

    struct ToolItem {
        ItemType type;
        std::string_view name;
        std::string_view detail;
        std::string item_texture;
    };

    std::vector<ResourceItem> resources;
    std::vector<ToolItem> tools;
    std::set<ItemType> seen_items;
    int resource_columns = 1;
    int tool_columns = 1;
    float resources_child_height = 0.0f;
    float tools_child_height = 0.0f;

    void draw_contents() override;
    void draw_resources();
    void draw_tools();
    void draw_resource_row(const ResourceItem& item, int id);
    std::vector<ResourceItem> get_resources();
    std::vector<ToolItem> get_tools();
    void update_layout();

public:
    void initialize() override;

    void reset() override {
        BaseWindow::reset();
        seen_items.clear();
    }
};
