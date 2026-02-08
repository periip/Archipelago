#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "core/logger.hpp"
#include "core/singleton.hpp"

class InventoryWindow : Singleton<InventoryWindow> {
    Logger logger;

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

    void draw_resources();
    void draw_tools();
    void draw_resource_row(const ResourceItem& item, int id);
    std::vector<ResourceItem> get_resources();
    std::vector<ToolItem> get_tools();

public:
    void initialize();
    void draw(bool& draw);
};
