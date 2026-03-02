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
        return static_cast<int>(type) < static_cast<int>(r.type);
    }

    bool operator==(const Recipe& r) const {
        return type == r.type;
    }
};
class CraftingWindow final : public BaseWindow {
    struct Recipe {
        ItemType type;
        std::string_view name;
        const std::vector<CraftingEntry>* requirements;
    };

template <>
struct std::hash<Recipe> {
    std::size_t operator()(const Recipe& r) const noexcept {
        return (std::hash<int>()(static_cast<int>(r.type)));
    }
};

class CraftingWindow : Singleton<CraftingWindow> {
    Logger logger;

    std::vector<Recipe> recipes;

    std::unordered_map<Recipe, bool> locked_recipe;

    void draw_contents() override;
    void draw_recipes();
    void draw_recipe(const Recipe& recipe, int id);

    void draw_requirement(const CraftingEntry& requirement, bool cut_text = false);

    void draw_locked_recipes();
    void draw_button(const Recipe& recipe, bool can_craft, bool already_has = false);

    void draw_tooltip(const Recipe& recipe, bool already_has = false);

public:
    void initialize() override;
};
