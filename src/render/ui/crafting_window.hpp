#pragma once

#include <string_view>
#include <vector>

#include "core/ecs/item_definitions.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"

class CraftingWindow : Singleton<CraftingWindow> {
    Logger logger;

    struct Recipe {
        ItemType type;
        std::string_view name;
        const std::vector<CraftingEntry>* requirements;
    };

    std::vector<Recipe> recipes;

    void draw_recipes();
    void draw_recipe(const Recipe& recipe, int id);
    void draw_requirement(const CraftingEntry& requirement);

public:
    void initialize();
    void draw(bool& draw);
};
