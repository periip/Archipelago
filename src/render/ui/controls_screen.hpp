#pragma once

#include <nlohmann/json.hpp>

#include "base_screen.hpp"

using json = nlohmann::json;

struct ControlBinding {
    std::string key;
    std::string action;
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(ControlBinding, key, action)
};

struct ControlsTab {
    std::string title;
    std::vector<ControlBinding> bindings;
};

struct PanelLayout;

class ControlsScreen : public BaseScreen {
public:
    ControlsScreen();
    ~ControlsScreen() = default;

    bool is_active() const override;
    void show();
    void hide();
    void update(float dt);
    void draw();

    PanelLayout make_layout(float W, float H);

private:
    void load_controls_from_json();
    void on_button_click(const std::string& label) override;
    void handle_scroll(double xoffset, double yoffset);
    void update_button_layout();
    void handle_key(int key, int scancode, int action, int mods);

    bool visible = false;
    bool pending_hide = false;

    int key_listener_id = -1;
    int scroll_listener_id = -1;

    std::vector<ControlsTab> control_tabs;

    int current_tab = 0;
    float scroll_offset = 0.f;
    float max_scroll = 0.f;
};
