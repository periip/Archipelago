#pragma once

#include <string>
#include <vector>

#include "core/logger.hpp"
#include "core/singleton.hpp"

class InventoryWindow : Singleton<InventoryWindow> {
    Logger logger;

    // TODO: This probably won't live here after inventory system is created
    struct ResourceItem {
        std::string name;
        int count = 0;
        std::string note;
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

public:
    void initialize();
    void draw(bool& draw);
};
