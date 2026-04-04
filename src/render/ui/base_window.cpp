#include "base_window.hpp"

#include <algorithm>
#include <cmath>

#include "../../core/game.hpp"
#include "../../core/player.hpp"
#include "imgui.h"
#include "render/ui/user_interface.hpp"
#include "systems/render_system.hpp"

int BaseWindow::open_window_count = 0;

BaseWindow::~BaseWindow() {
    unregister_key_listener();
    if (window_opened_listener_id != -1) {
        ::on_any_window_opened.remove(window_opened_listener_id);
    }
}

void BaseWindow::initialize_window(const std::string_view title, const std::string_view subtitle,
                                   const int key = GLFW_KEY_UNKNOWN) {
    std::string logger_string(title);
    logger_string.erase(std::remove(logger_string.begin(), logger_string.end(), ' '), logger_string.end());
    logger = Logger(logger_string, LoggerCategory::Render);
    window_title = title;
    window_subtitle = subtitle;
    toggle_key = key;
    open = false;

    // Register the toggle key if its present
    if (key != GLFW_KEY_UNKNOWN) {
        register_key_listener();
    }

    // Register listener for when any window is opened
    window_opened_listener_id = ::on_any_window_opened.listen(this, &BaseWindow::on_any_window_opened);
}

void BaseWindow::draw_default_header() const {
    if (!window_subtitle.empty()) {
        ImGui::TextUnformatted(window_subtitle.c_str());
    }
    // ImGui::TextUnformatted(format("Press '%s' again or ESC to close", static_cast<char>(toggle_key)).c_str());
    ImGui::TextUnformatted(format("Press '%s' again to close", get_key_name().c_str()).c_str());
    ImGui::Separator();
}

void BaseWindow::apply_dynamic_height(const float target_height, const float min_height, const bool lock_height) {
    const float resolved_height = std::max(target_height, min_height);
    min_size = ImVec2(min_size.x, resolved_height);
    max_size = ImVec2(max_size.x, lock_height ? resolved_height : FLT_MAX);

    if (std::fabs(ImGui::GetWindowSize().y - resolved_height) > 0.5f) {
        ImGui::SetWindowSize(ImVec2(ImGui::GetWindowSize().x, resolved_height));
    }
}

void BaseWindow::apply_wrapped_grid_height(const std::size_t item_count, const float available_width,
                                           const float slot_width, const float row_height, const float height_padding,
                                           int& out_columns, const float min_height, const bool lock_height) {
    const ImGuiStyle& style = ImGui::GetStyle();
    const float content_width = std::max(1.0f, available_width);
    out_columns = std::max(
        1, static_cast<int>(std::floor((content_width + style.ItemSpacing.x) / (slot_width + style.ItemSpacing.x))));
    const int rows =
        std::max(1, static_cast<int>((item_count + static_cast<std::size_t>(out_columns) - 1) / out_columns));
    const float grid_height =
        static_cast<float>(rows) * row_height + (static_cast<float>(rows) - 1) * style.ItemSpacing.y;
    apply_dynamic_height(grid_height + height_padding, min_height, lock_height);
}

void BaseWindow::set_open(const bool should_open) {
    if (should_open && !open) {
        ::on_any_window_opened.dispatch(this);
        open_window_count++;
    } else if (!should_open && open) {
        open_window_count--;
    }
    open = should_open;
}

void BaseWindow::toggle_open() {
    if (Game::get_instance()->state == Game::State::PAUSED || g_player.dead() ||
        Game::get_instance()->state == Game::State::CUTSCENE) {
        return;
    }
    set_open(!is_open());
}

void BaseWindow::draw() {
    if (!open || g_player.dead() || Game::get_instance()->state == Game::State::CUTSCENE) {
        return;
    }
    if (Game::get_instance()->state == Game::State::PAUSED && !should_draw_when_paused()) {
        return;
    }

    const bool was_open = open;
    ImGui::SetNextWindowSizeConstraints(min_size, max_size);
    ImGui::SetNextWindowSize(default_size, ImGuiCond_FirstUseEver);
    ImGui::Begin(window_title.c_str(), &open, get_window_flags());
    ImGui::PushTextWrapPos(0.0f);
    draw_default_header();
    draw_contents();
    ImGui::PopTextWrapPos();
    ImGui::End();

    // ImGui closed the window via the X button
    if (was_open && !open) {
        open_window_count--;
    }
}

ImGuiWindowFlags BaseWindow::get_window_flags() const {
    return ImGuiWindowFlags_None;
}

void BaseWindow::register_key_listener() {
    unregister_key_listener();
    key_listener_id = on_key_pressed.listen(this, &BaseWindow::on_key);
    logger.info("Registered key listener with ID: %d", key_listener_id);
}

void BaseWindow::unregister_key_listener() {
    if (key_listener_id == -1) {
        return;
    }
    on_key_pressed.remove(key_listener_id);
    key_listener_id = -1;
}

void BaseWindow::on_key(const int key, int /*scancode*/, const int action, int /*mods*/) {
    if (action != GLFW_PRESS) {
        return;
    }

    // ESC closes any open window
    if (key == GLFW_KEY_ESCAPE && open) {
        set_open(false);
        logger.info("%s window closed via ESC", window_title.c_str());
        return;
    }

    if (key != toggle_key) {
        return;
    }

    toggle_open();
    logger.info("%s window %s", window_title.c_str(), open ? "opened" : "closed");
}

void BaseWindow::on_any_window_opened(void* sender) {
    if (sender != this && open) {
        open = false;
        logger.info("%s window auto-closed", window_title.c_str());
        open_window_count--;
    }
}

void BaseWindow::set_hint_text(const std::string& text) {
    hint_text = text;
}

float BaseWindow::get_hint_popup_height(const float child_width) const {
    if (hint_text.empty() || hint_dismissed) {
        return 0.f;
    }

    const ImGuiStyle& style = ImGui::GetStyle();
    const float wrapped_text_width = std::max(1.0f, child_width - style.WindowPadding.x * 2.0f);
    const float text_height = ImGui::CalcTextSize(hint_text.c_str(), nullptr, false, wrapped_text_width).y;
    return style.WindowPadding.y * 2.0f + text_height + style.ItemSpacing.y + ImGui::GetFrameHeight();
}

void BaseWindow::draw_hint_popup() {
    const float hint_height = get_hint_popup_height(ImGui::GetContentRegionAvail().x);
    if (hint_height <= 0.f) {
        return;
    }

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.15f, 0.15f, 0.3f, 0.9f));
    ImGui::BeginChild("##hint", ImVec2(0, hint_height), true,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.2f, 0.2f, 1.0f));  // make it red
    ImGui::TextWrapped("%s", hint_text.c_str());
    ImGui::PopStyleColor();
    if (ImGui::SmallButton("Got it!")) {
        hint_dismissed = true;
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::Spacing();
}

void BaseWindow::reset_hint() {
    hint_dismissed = false;
}

// helper for dealing with special key printing case
std::string BaseWindow::get_key_name() const {
    // glfwGetKeyName does not print Tab sadly...
    const char* name = glfwGetKeyName(toggle_key, 0);
    if (name) {
        return name;
    }
    switch (toggle_key) {
        case GLFW_KEY_TAB:
            return "Tab";
        case GLFW_KEY_ESCAPE:
            return "Esc";
        case GLFW_KEY_LEFT_SHIFT:
            return "Shift";
        default:
            return "?";
    }
}
