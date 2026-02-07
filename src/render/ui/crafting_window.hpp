#pragma once

#include <string>
#include <vector>

#include "core/logger.hpp"
#include "core/singleton.hpp"

class CraftingWindow : Singleton<CraftingWindow> {
    Logger logger;

    // TODO: This probably won't live here after the inventory system is created
    struct Requirement {
        std::string name;
        int have = 0;
        int need = 0;
    };

    struct Recipe {
        std::string name;
        std::vector<Requirement> requirements;
    };

    std::vector<Recipe> recipes;

    void draw_recipes();
    void draw_recipe(const Recipe& recipe, int id);
    void draw_requirement(const Requirement& requirement);
    bool can_craft(const Recipe& recipe) const;

public:
    void initialize();
    void draw(bool& draw);
};
