#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "base_window.hpp"

class InventoryWindow final : public BaseWindow {
    struct ResourceItem {
        std::string_view name;
        int count = 0;
        std::string_view tooltip;
    };

    struct ToolItem {
        std::string_view name;
        std::string_view detail;
    };

    std::vector<ResourceItem> resources;
    std::vector<ToolItem> tools;

    void draw_contents() override;
    void draw_resources();
    void draw_tools();
    void draw_resource_row(const ResourceItem& item, int id);
    std::vector<ResourceItem> get_resources();
    std::vector<ToolItem> get_tools();

public:
    void initialize() override;
};
