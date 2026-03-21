#pragma once
#include <string>
#include <vector>

#include "core/ecs/components.hpp"
#include "core/event.hpp"
#include "core/logger.hpp"

struct ScreenButton {
    std::string label;
    float nx, ny, nw, nh;
    bool hovered = false;
    bool disabled = false;
};

class BaseScreen {
protected:
    Logger logger;
    std::vector<ScreenButton> buttons;

    int mouse_move_id = -1;
    int mouse_click_id = -1;

    void register_listeners();
    void unregister_listeners();

    bool hit_test(const ScreenButton& b, float mx, float my) const;
    void draw_button_rect(float cx, float cy, float bw, float bh, bool hovered);
    void draw_buttons();

    virtual void on_button_click(const std::string& label) = 0;
    virtual bool is_active() const = 0;

public:
    BaseScreen() = default;
    virtual ~BaseScreen();

    void handle_mouse_move(double mx, double my);
    void handle_mouse_click(int btn, int action, int mods);

    void draw_screen(const std::string& background_texture);

    void draw_bordered_rect(float cx, float cy, float bw, float bh, vec4 fill, vec4 border, float border_px);
    void draw_button_rect_disabled(float cx, float cy, float bw, float bh);
    void draw_panel(float cx, float cy, float pw, float ph);

    const vec4 DARK_ESPRESSO = {0.06f, 0.04f, 0.01f, 1.0f};
    const vec4 BURNT_SIENNA = {0.18f, 0.11f, 0.05f, 1.0f};
    const vec4 WALNUT_BROWN = {0.32f, 0.22f, 0.10f, 1.0f};
    const vec4 DRIFTWOOD = {0.22f, 0.17f, 0.11f, 0.96f};
    const vec4 WARM_DRIFTWOOD = {0.42f, 0.32f, 0.18f, 0.55f};

    const vec4 DARK_MAHOGANY = {0.10f, 0.06f, 0.02f, 1.0f};
    const vec4 SLATE_TEAL = {0.28f, 0.35f, 0.32f, 0.92f};
    const vec4 SEAFOAM_TEAL = {0.38f, 0.48f, 0.44f, 0.95f};
    const vec4 SAGE_HIGHLIGHT = {0.55f, 0.65f, 0.55f, 0.35f};
    const vec4 SHADOW_BLACK = {0.05f, 0.03f, 0.01f, 0.50f};

    const vec4 PARCHMENT_GOLD = {0.92f, 0.88f, 0.62f, 1.0f};
    const vec4 BLOODIED_GOLD = {0.72f, 0.38f, 0.12f, 1.0f};
    const vec4 DARK_BARK = {0.04f, 0.02f, 0.01f, 0.90f};

    const vec4 MOSS_GREEN = {0.52f, 0.60f, 0.22f, 1.0f};
    const vec4 DEEP_BARK = {0.08f, 0.05f, 0.02f, 1.0f};
    const vec4 LICHEN_YELLOW = {0.75f, 0.80f, 0.38f, 0.45f};

    const vec4 PITCH_BLACK = {0.02f, 0.01f, 0.00f, 0.90f};
    const vec4 AMBER_GOLD = {0.72f, 0.55f, 0.18f, 1.0f};
    const vec4 SUNBLEACHED_GOLD = {0.90f, 0.78f, 0.40f, 0.50f};

    const vec4 GREYED = {0.15f, 0.15f, 0.13f, 0.75f};
    const vec4 GREYED_GOLD = {0.45f, 0.42f, 0.35f, 0.6f};

    const vec4 DIMED_BACKGROUND = {0.f, 0.f, 0.f, 0.45f};

    const vec4 NAME_COLOUR = {1.f, 0.85f, 0.4f, 1.f};
    const vec4 DIALOGE_COLOUR = {0.9f, 0.85f, 0.75f, 1.f};
    const vec4 HINT_COLOUR = {0.6f, 0.6f, 0.6f, 1.f};
};
