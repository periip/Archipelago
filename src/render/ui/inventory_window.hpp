#pragma once

#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "base_window.hpp"
#include "core/ecs/components.hpp"

class InventoryWindow final : public BaseWindow {
    struct UnstackableItem {
        ItemType type;
        std::string_view name;
        std::string_view detail;
        std::string item_texture;

        UnstackableItem(const std::string& it = "TWIG", const std::string& n = "error", const std::string& d = "error",
                        const std::string& t = "error") :
            type(it),
            name(n),
            detail(d),
            item_texture(t) {}
    };

    struct StackableItem : public UnstackableItem {
        int count;

        StackableItem(const std::string& it = "TWIG", const std::string& n = "error", int amt = 0,
                      const std::string& d = "error", const std::string& t = "error") :
            UnstackableItem(it, n, d, t),
            count(amt) {}
    };

    // std::vector<ResourceItem> resources;
    // std::vector<ToolItem> tools;
    std::set<ItemType> seen_items;
    std::vector<StackableItem> resources;
    std::vector<UnstackableItem> tools;
    std::vector<UnstackableItem> key_items;
  
    int resource_columns = 1;
    int tool_columns = 1;
    int key_item_columns = 1;
    float resources_child_height = 0.0f;
    float tools_child_height = 0.0f;
    float key_items_child_height = 0.0f;

    void draw_contents() override;
    void draw_resources();
    void draw_tools();
    void render_item_icon(const bool is_consumable, const Texture& texture, const vec4& ui_coords,
                          const UnstackableItem& item);
    void draw_key_items();
    void draw_resource_row(const StackableItem& item, int id);

    std::vector<StackableItem> get_resources();
    std::vector<UnstackableItem> get_tools();
    std::vector<UnstackableItem> get_key_items();
    void update_layout();

public:
    void initialize() override;

    void reset() override {
        BaseWindow::reset();
        seen_items.clear();
    }
};
