#include "base_screen.hpp"

#include "../../core/sound_engine.hpp"
#include "core/glad.hpp"
#include "render/utilities.hpp"
#include "systems/render_system.hpp"

BaseScreen::~BaseScreen() {
    unregister_listeners();
}

void BaseScreen::register_listeners() {
    mouse_move_id = on_mouse_move.listen(this, &BaseScreen::handle_mouse_move);
    mouse_click_id = on_mouse_button.listen(this, &BaseScreen::handle_mouse_click);
}

void BaseScreen::unregister_listeners() {
    if (mouse_move_id != -1) {
        on_mouse_move.remove(mouse_move_id);
        mouse_move_id = -1;
    }
    if (mouse_click_id != -1) {
        on_mouse_button.remove(mouse_click_id);
        mouse_click_id = -1;
    }
}

bool BaseScreen::hit_test(const ScreenButton& b, float mx, float my) const {
    if (b.disabled) {
        return false;
    }
    auto* rs = RenderSystem::get_instance();

    // const float cx = b.nx * static_cast<float>(rs->get_window_width());
    // const float cy = b.ny * static_cast<float>(rs->get_window_height());
    // const float hw = b.nw * static_cast<float>(rs->get_window_width()) * 0.5f;
    // const float hh = b.nh * static_cast<float>(rs->get_window_height()) * 0.5f;
    // return mx >= cx - hw && mx <= cx + hw && my >= cy - hh && my <= cy + hh;

    const float cx = b.nx * static_cast<float>(rs->get_logical_width());
    const float cy = b.ny * static_cast<float>(rs->get_logical_height());
    const float hw = b.nw * static_cast<float>(rs->get_logical_width()) * 0.5f;
    const float hh = b.nh * static_cast<float>(rs->get_logical_height()) * 0.5f;

    return mx >= cx - hw && mx <= cx + hw && my >= cy - hh && my <= cy + hh;
}

void BaseScreen::draw_buttons() {
    auto* rs = RenderSystem::get_instance();
    const auto W = static_cast<float>(rs->get_window_width());
    const auto H = static_cast<float>(rs->get_window_height());

    for (auto& b : buttons) {
        const float cx = b.nx * W, cy = b.ny * H;
        const float bw = b.nw * W, bh = b.nh * H;
        draw_button_rect(cx, cy, bw, bh, b.hovered);
        rs->draw_text_screen_space(b.label, "SourceSansPro-Regular", cx, cy, 0.45f, DARK_BARK);
        rs->draw_text_screen_space(b.label, "SourceSansPro-Regular", cx, cy, 0.45f, PARCHMENT_GOLD);
    }
}

void BaseScreen::draw_screen(const std::string& background_texture) {
    auto* rs = RenderSystem::get_instance();
    if (!background_texture.empty()) {
        rs->draw_fullscreen_texture(background_texture);
    }
    draw_buttons();
}

void BaseScreen::handle_mouse_move(double mx, double my) {
    if (Game::get_instance()->state == Game::State::CUTSCENE) {
        return;
    }
    if (!is_active()) {
        return;
    }
    // my = RenderSystem::get_instance()->get_window_height() - my;
    my = RenderSystem::get_instance()->get_logical_height() - my;

    for (auto& b : buttons) {
        const bool new_hovered = hit_test(b, static_cast<float>(mx), static_cast<float>(my));
        if (new_hovered && !b.hovered) {
            SoundEngine::get_instance()->play_sound("ui/hover_2", 0.75f);
        }
        b.hovered = new_hovered;
    }
}

void BaseScreen::handle_mouse_click(int btn, int action, int /*mods*/) {
    if (Game::get_instance()->state == Game::State::CUTSCENE) {
        return;
    }
    if (!is_active()) {
        return;
    }
    if (btn != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_RELEASE) {
        return;
    }
    double mx, my;
    glfwGetCursorPos(RenderSystem::get_instance()->get_window(), &mx, &my);
    // my = RenderSystem::get_instance()->get_window_height() - my;
    my = RenderSystem::get_instance()->get_logical_height() - my;
    for (auto& b : buttons) {
        if (hit_test(b, static_cast<float>(mx), static_cast<float>(my))) {
            SoundEngine::get_instance()->play_sound("ui/click", 0.75f);
            on_button_click(b.label);
            return;
        }
    }
}

void BaseScreen::draw_bordered_rect(float cx, float cy, float bw, float bh, vec4 fill, vec4 border, float border_px) {
    auto* rs = RenderSystem::get_instance();
    rs->draw_rect_screen_space(cx, cy, bw, bh, border);
    rs->draw_rect_screen_space(cx, cy, bw - border_px, bh - border_px, fill);
}

void BaseScreen::draw_button_rect(float cx, float cy, float bw, float bh, bool hovered) {
    auto* rs = RenderSystem::get_instance();

    // boarder
    rs->draw_rect_screen_space(cx, cy, bw, bh, DARK_MAHOGANY);
    // fill
    rs->draw_rect_screen_space(cx, cy, bw - 6.f, bh - 6.f, hovered ? SEAFOAM_TEAL : SLATE_TEAL);
    // highlight
    rs->draw_rect_screen_space(cx, cy + bh * 0.5f - 5.f, bw - 10.f, 3.f, SAGE_HIGHLIGHT);
    // shadow
    rs->draw_rect_screen_space(cx, cy - bh * 0.5f + 4.f, bw - 10.f, 3.f, SHADOW_BLACK);
}

void BaseScreen::draw_button_rect_disabled(float cx, float cy, float bw, float bh) {
    auto* rs = RenderSystem::get_instance();
    rs->draw_rect_screen_space(cx, cy, bw, bh, DARK_MAHOGANY);
    rs->draw_rect_screen_space(cx, cy, bw - 6.f, bh - 6.f, GREYED);
}

void BaseScreen::draw_panel(float cx, float cy, float pw, float ph) {
    auto* rs = RenderSystem::get_instance();
    // boarder
    rs->draw_rect_screen_space(cx, cy, pw + 16.f, ph + 16.f, DARK_ESPRESSO);
    // rocky part
    rs->draw_rect_screen_space(cx, cy, pw + 10.f, ph + 10.f, BURNT_SIENNA);
    // inner boarder
    rs->draw_rect_screen_space(cx, cy, pw + 4.f, ph + 4.f, WALNUT_BROWN);
    // wood fill
    rs->draw_rect_screen_space(cx, cy, pw, ph, DRIFTWOOD);
    // top highlight
    rs->draw_rect_screen_space(cx, cy + ph * 0.5f - 4.f, pw - 12.f, 2.f, WARM_DRIFTWOOD);
}
