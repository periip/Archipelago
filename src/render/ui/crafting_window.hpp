#pragma once

#include <string_view>
#include <vector>

#include "base_window.hpp"
#include "core/ecs/item_definitions.hpp"

struct Recipe {
    ItemType type;
    std::string_view name;
    const std::vector<CraftingEntry>* requirements;

    bool operator<(const Recipe& r) const {
        return type < r.type;
    }

    bool operator==(const Recipe& r) const {
        return type == r.type;
    }
};

template <>
struct std::hash<Recipe> {
    std::size_t operator()(const Recipe& r) const noexcept {
        return std::hash<std::string>()(r.type);
    }
};

class CraftingWindow final : public BaseWindow {
    Logger logger;

    std::vector<Recipe> recipes;
    int recipe_columns = 1;

    void draw_contents() override;
    void draw_recipes();
    void draw_recipe(const Recipe& recipe, int id);
    void update_layout();

    void draw_button(const Recipe& recipe, bool can_craft, bool already_has = false);

    void draw_tooltip(const Recipe& recipe, bool already_has = false);

public:
    std::unordered_map<Recipe, bool> locked_recipe;

    void draw_locked_recipes();
    void reset_locked_recipes();

    void reset() override {
        BaseWindow::reset();  // resets the hint
        reset_locked_recipes();
    }

    void initialize() override;

    static void draw_requirement(const CraftingEntry& requirement, bool cut_text = false);
};
