#pragma once

#include "core/logger.hpp"
#include "core/singleton.hpp"
#include "crafting_window.hpp"
#include "inventory_window.hpp"

class UserInterface final : Singleton<UserInterface> {
    // Windows
    CraftingWindow crafting_window;
    InventoryWindow inventory_window;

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
};
