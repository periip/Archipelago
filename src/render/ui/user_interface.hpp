#pragma once

#include "base_window.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"

class UserInterface final : Singleton<UserInterface> {
    // Windows
    std::vector<std::unique_ptr<BaseWindow>> windows;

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
