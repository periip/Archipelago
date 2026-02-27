#pragma once

#include <string_view>
#include <vector>

#include "base_window.hpp"
#include "core/ecs/item_definitions.hpp"

class CraftingWindow final : public BaseWindow {
    struct Recipe {
        ItemType type;
        std::string_view name;
        const std::vector<CraftingEntry>* requirements;
    };

    std::vector<Recipe> recipes;

    void draw_contents() override;
    void draw_recipes();
    void draw_recipe(const Recipe& recipe, int id);
    void draw_requirement(const CraftingEntry& requirement);

public:
    void initialize() override;
};
