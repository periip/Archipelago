#include "pause_screen.hpp"

#include "core/game.hpp"
#include "core/utilities.hpp"
#include "systems/render_system.hpp"

namespace {
const float SLIDE_SPEED = 8.f;

const float PANEL_NX = 0.18f;
const float PANEL_NY = 0.50f;
const float PANEL_NW = 0.28f;
const float PANEL_NH = 0.70f;

const std::string SAVE_PATH = save_path("slot_1.json");
}  // namespace

PauseScreen::PauseScreen() {
    logger = Logger("PauseScreen", LoggerCategory::Core);
    buttons = {{"Resume", PANEL_NX, 0.52f, 0.20f, 0.07f},
               {"Save", PANEL_NX, 0.43f, 0.20f, 0.07f},
               {"Controls", PANEL_NX, 0.34f, 0.20f, 0.07f},
               {"Title", PANEL_NX, 0.25f, 0.20f, 0.07f}};

    offset_x = -99999.f;
    target_offset_x = -99999.f;
}

bool PauseScreen::is_active() const {
    return visible;
}

void PauseScreen::show() {
    auto* rs = RenderSystem::get_instance();
    offset_x = -PANEL_NW * static_cast<float>(rs->get_window_width()) * 1.5f;
    target_offset_x = 0.f;
    visible = true;
    register_listeners();
}

void PauseScreen::hide() {
    auto* rs = RenderSystem::get_instance();
    target_offset_x = -PANEL_NW * static_cast<float>(rs->get_window_width()) * 1.5f;
    // Also close controls if open
    if (controls_screen.is_active()) {
        controls_screen.hide();
    }
}

void PauseScreen::update(float dt) {
    if (pending_show_controls) {
        pending_show_controls = false;
        controls_screen.show();
    }

    const float alpha = 1.f - std::exp(-SLIDE_SPEED * dt * 0.001f);
    offset_x += (target_offset_x - offset_x) * alpha;

    auto* rs = RenderSystem::get_instance();
    const float fully_out = -PANEL_NW * static_cast<float>(rs->get_window_width()) * 1.4f;
    if (visible && target_offset_x < 0.f && offset_x <= fully_out) {
        visible = false;
        unregister_listeners();
    }

    controls_screen.update(dt);
}

void PauseScreen::draw() {
    if (!visible) {
        return;
    }

    auto* rs = RenderSystem::get_instance();
    const auto W = static_cast<float>(rs->get_window_width());
    const auto H = static_cast<float>(rs->get_window_height());

    rs->draw_rect_screen_space(W * 0.5f, H * 0.5f, W, H, DIMED_BACKGROUND);

    const float px = PANEL_NX * W + offset_x;
    const float py = PANEL_NY * H;
    const float pw = PANEL_NW * W;
    const float ph = PANEL_NH * H;

    draw_panel(px, py, pw, ph);

    rs->draw_text_screen_space("PAUSED", "SourceSansPro-Regular", px, py + ph * 0.5f - 40.f, 0.6f, DARK_BARK);
    rs->draw_text_screen_space("PAUSED", "SourceSansPro-Regular", px, py + ph * 0.5f - 40.f, 0.6f, PARCHMENT_GOLD);

    for (auto& b : buttons) {
        const float bx = b.nx * W + offset_x;
        const float by = b.ny * H;
        const float bw = b.nw * W;
        const float bh = b.nh * H;

        draw_button_rect(bx, by, bw, bh, b.hovered);
        rs->draw_text_screen_space(b.label, "SourceSansPro-Regular", bx, by, 0.45f, DARK_BARK);
        rs->draw_text_screen_space(b.label, "SourceSansPro-Regular", bx, by, 0.45f, PARCHMENT_GOLD);
    }

    // Controls overlay draws on top  handles its own visibility guard
    controls_screen.draw();
}

void PauseScreen::on_button_click(const std::string& label) {
    auto* game = Game::get_instance();

    if (label == "Resume") {
        game->state = Game::State::PLAYING;
        hide();
    } else if (label == "Save") {
        game->save(SAVE_PATH);
        game->state = Game::State::PLAYING;
        hide();
    } else if (label == "Title") {
        game->state = Game::State::START_SCREEN;
        hide();
    } else if (label == "Controls") {
        pending_show_controls = true;
    }
}
