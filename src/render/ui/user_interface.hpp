#pragma once

#include "core/common.hpp"
#include "core/logger.hpp"
#include "crafting_window.hpp"
#include "inventory_window.hpp"

class UserInterface final : Singleton<UserInterface> {
    // Windows
    CraftingWindow crafting_window;
    InventoryWindow inventory_window;
    bool balls_test;

    // ImGui state
    bool show_inventory_window = false;  // Tracks if the inventory window should be
                                         // displayed (toggled by "I" key)
    bool show_crafting_window = false;   // Tracks if the crafting window should
                                         // be displayed (toggled by "C" key)
    int key_listener_id = -1;            // event listener id

public:
    Logger logger;

    /**
     * @brief Cleanup ImGui resources
     */
    ~UserInterface() override;
    /**
     * @brief Initialize ImGui context and backends
     */
    void initialize(GLFWwindow* window);
    /**
     * @brief Render ImGui windows and widgets
     */
    void render();
    /**
     * @brief Handle keyboard input for toggling UI windows: "I" for Inventory,
     * "C" for Crafting Menu
     * @listen on_key_pressed
     */
    void on_key(int key, int scancode, int action, int mods);
};
