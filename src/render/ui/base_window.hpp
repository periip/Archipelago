#pragma once

#include <cfloat>
#include <cstddef>
#include <imgui.h>
#include <string>
#include <string_view>

#include "core/event.hpp"
#include "core/glad.hpp"
#include "core/logger.hpp"

class BaseWindow {
protected:
    Logger logger;
    ImVec2 min_size = ImVec2(0.f, 0.f);
    ImVec2 max_size = ImVec2(FLT_MAX, FLT_MAX);
    ImVec2 default_size = ImVec2(0.0f, 0.0f);

    void initialize_window(std::string_view title, std::string_view subtitle, int key);
    void draw_default_header() const;
    void apply_dynamic_height(float target_height, float min_height = 0.f, bool lock_height = true);
    void apply_wrapped_grid_height(std::size_t item_count, float available_width, float slot_width, float row_height,
                                   float height_padding, int& out_columns, float min_height = 0.f,
                                   bool lock_height = true);

    void set_open(bool should_open);
    virtual void toggle_open();
    void set_hint_text(const std::string& text);
    [[nodiscard]] float get_hint_popup_height(float child_width) const;
    void draw_hint_popup();
    void reset_hint();

    /**
     * Override this method to determine what is drawn in the window.
     */
    virtual void draw_contents() = 0;
    [[nodiscard]] virtual ImGuiWindowFlags get_window_flags() const;

public:
    BaseWindow() = default;
    virtual ~BaseWindow();

    BaseWindow(const BaseWindow&) = delete;
    BaseWindow& operator=(const BaseWindow&) = delete;

    /**
     * Override this method to initialize each window.
     */
    virtual void initialize() = 0;

    virtual void draw();

    virtual bool should_draw_when_paused() const {
        return false;
    }

    virtual void reset() {
        reset_hint();
    }

    static bool any_window_open() {
        return open_window_count > 0;
    }

    [[nodiscard]] bool is_open() const {
        return open;
    }

private:
    std::string window_title;
    std::string window_subtitle;
    int toggle_key = GLFW_KEY_UNKNOWN;
    int key_listener_id = -1;
    int window_opened_listener_id = -1;
    bool open = false;
    static int open_window_count;
    std::string hint_text;
    bool hint_shown = false;      // true once the player has dismissed it
    bool hint_dismissed = false;  // set true when they click "Got it"

    void register_key_listener();
    void unregister_key_listener();
    void on_key(int key, int scancode, int action, int mods);
    void on_any_window_opened(void* sender);
    std::string get_key_name() const;
};
