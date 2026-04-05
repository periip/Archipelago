#pragma once

#include "base_window.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"
#include "death_screen.hpp"
#include "render/ui/old_man_screen.hpp"

class NoteWindow;
class CraftingWindow;

class UserInterface final : Singleton<UserInterface> {
    // Windows
    std::vector<std::unique_ptr<BaseWindow>> windows;
    CraftingWindow* crafting_window = nullptr;
    NoteWindow* note_window = nullptr;
    DeathScreen death_screen;
    OldManScreen old_man_screen;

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

    DeathScreen& get_death_screen() {
        return death_screen;
    }

    OldManScreen& get_old_man_screen() {
        return old_man_screen;
    }

    NoteWindow& get_note_window();

    bool check_imgui_wants_mouse();

    void reset_windows();

    void reset_crafting_window();
};
