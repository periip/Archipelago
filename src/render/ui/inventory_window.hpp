#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "core/logger.hpp"
#include "core/singleton.hpp"

class InventoryWindow : Singleton<InventoryWindow> {
    Logger logger;

    // TODO: This probably won't live here after inventory system is created
    struct ResourceItem {
        std::string_view name;
        int count = 0;
        std::string_view tooltip;
    };

    struct ToolItem {
        std::string name;
        std::string detail;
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
    void on_open();
    void draw(bool& draw);
};
