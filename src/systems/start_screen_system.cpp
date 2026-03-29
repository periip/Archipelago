#include "systems/start_screen_system.hpp"

#include <GLFW/glfw3.h>

#include "core/game.hpp"
#include "core/sound_engine.hpp"
#include "systems/render_system.hpp"
#include "systems/world_system.hpp"

namespace {
const float CENTER_X = 0.50f;
const float BTN_TOP_Y = 0.55f;
const float BTN_SPACING = 0.115f;
const float BTN_W = 0.24f;
const float BTN_H = 0.08f;

const std::string TITLE = "ARCHIPELAGO";
const std::string FONT_TITLE = "MedievalSharp-Regular";
const std::string FONT_BUTTON = "SourceSansPro-Regular";
const float TS = 2.0f;

const float PAD_X = 0.04f;
const float PAD_Y = 0.07f;

// TODO(Leave)(peyton): Add more save slots & a second UI screen for it
const std::string SAVE_PATH = save_path("slot_1.json");
}  // namespace

void StartScreenSystem::initialize(int a_priority) {
    const std::string path = SAVE_PATH;
    const bool has_save = std::filesystem::exists(path);

    buttons = {
        {"NEW GAME", CENTER_X, BTN_TOP_Y, BTN_W, BTN_H, false, false},
        {"LOAD GAME", CENTER_X, BTN_TOP_Y - BTN_SPACING, BTN_W, BTN_H, false, !has_save},
        {"QUIT GAME", CENTER_X, BTN_TOP_Y - BTN_SPACING * 2, BTN_W, BTN_H, false, false},
        {"SETTINGS", CENTER_X, BTN_TOP_Y - BTN_SPACING * 3, BTN_W, BTN_H, false, false},
    };
    register_listeners();
    GameSystem::initialize(a_priority);
}

bool StartScreenSystem::is_active() const {
    return Game::get_instance()->state == Game::State::START_SCREEN;
}

void StartScreenSystem::step(float /*dt*/) {
    buttons[1].disabled = !std::filesystem::exists(SAVE_PATH);

    const bool active = is_active();

    // Stop game music/sounds when returning to start screen
    if (active && !m_was_active) {
        SoundEngine::get_instance()->stop_music();
        SoundEngine::get_instance()->stop_all_sounds();
    }
    m_was_active = active;

    if (!active) {
        return;
    }

    auto* rs = RenderSystem::get_instance();
    const auto W = static_cast<float>(rs->get_window_width());
    const auto H = static_cast<float>(rs->get_window_height());

    rs->draw_fullscreen_texture("ui/start_screen_3");

    const float TX = W * 0.5f;
    const float TY = H * 0.82f;

    // title shadow
    rs->draw_text_screen_space(TITLE, FONT_TITLE, TX + 6.f, TY - 6.f, TS, PITCH_BLACK);

    // title
    rs->draw_text_screen_space(TITLE, FONT_TITLE, TX, TY, TS, AMBER_GOLD);

    // title shine
    rs->draw_text_screen_space(TITLE, FONT_TITLE, TX, TY + 2.f, TS, SUNBLEACHED_GOLD);

    // panel
    const float top = buttons.front().ny + buttons.front().nh * 0.5f + PAD_Y;
    const float bottom = buttons.back().ny - buttons.back().nh * 0.5f - PAD_Y;
    const float left = buttons.front().nx - buttons.front().nw * 0.5f - PAD_X;
    const float right = buttons.front().nx + buttons.front().nw * 0.5f + PAD_X;

    const float panel_cx = (left + right) * 0.5f * W;
    const float panel_cy = (top + bottom) * 0.5f * H;
    const float panel_w = (right - left) * W;
    const float panel_h = (top - bottom) * H;

    draw_panel(panel_cx, panel_cy, panel_w, panel_h);

    // buttons
    for (auto& b : buttons) {
        const float cx = b.nx * W, cy = b.ny * H;
        const float bw = b.nw * W, bh = b.nh * H;

        if (b.disabled) {
            draw_button_rect_disabled(cx, cy, bw, bh);
            rs->draw_text_screen_space(b.label, FONT_BUTTON, cx, cy, 0.42f, GREYED_GOLD);
        } else {
            draw_button_rect(cx, cy, bw, bh, b.hovered);
            rs->draw_text_screen_space(b.label, FONT_BUTTON, cx + 1.f, cy - 1.f, 0.42f, DARK_BARK);
            rs->draw_text_screen_space(b.label, FONT_BUTTON, cx, cy, 0.42f, PARCHMENT_GOLD);
        }
    }
}

void StartScreenSystem::on_button_click(const std::string& label) {
    if (label == "NEW GAME") {
        Game::get_instance()->new_game();
    } else if (label == "LOAD GAME") {
        const std::string path = SAVE_PATH;
        // Check a save exists before loading
        if (std::filesystem::exists(path)) {
            Game::get_instance()->load(path);
            Game::get_instance()->state = Game::State::PLAYING;
            // Note for Peyton: This should be changed when the world is playing music based on different islands and
            // time(day/night)
            SoundEngine::get_instance()->play_music("forest_theme");
            SoundEngine::get_instance()->set_music_volume(0.07f);
        }
    } else if (label == "QUIT GAME") {
        // exit to desktop
        glfwSetWindowShouldClose(RenderSystem::get_instance()->get_window(), GLFW_TRUE);

    } else if (label == "SETTINGS") {
        // todo(Leave)
    }
}
