#include "death_screen.hpp"

#include "core/config.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "systems/render_system.hpp"

DeathScreen::DeathScreen() {
    logger = Logger("DeathScreen", LoggerCategory::Render);

    const std::string path = assets_path() + "death_messages.json";
    try {
        Config cfg(path);
        death_messages = cfg.get<std::vector<std::string>>("messages");
    } catch (...) {
        death_messages.push_back("Darkness takes you.");
        logger.error("Did not load death_messages.json");
    }
}

void DeathScreen::show() {
    if (visible) {
        return;
    }
    visible = true;

    if (!death_messages.empty()) {
        death_message_idx = Randomizer::get_random_int(0, static_cast<int>(death_messages.size()) - 1);
    }
    register_listeners();
}

void DeathScreen::hide() {
    if (!visible) {
        return;
    }
    visible = false;
    unregister_listeners();
}

void DeathScreen::handle_key(int /*key*/, int action) {
    // Any key respawn
    if (!visible || action != GLFW_RELEASE) {
        return;
    }
    if (!g_player.can_respawn()) {
        return;
    }
    hide();
    g_player.respawn();
}

void DeathScreen::draw() {
    if (!visible) {
        return;
    }

    auto* rs = RenderSystem::get_instance();
    const float W = static_cast<float>(rs->get_window_width());
    const float H = static_cast<float>(rs->get_window_height());

    // Full-screen dim
    rs->draw_rect_screen_space(W * 0.5f, H * 0.5f, W, H, DIMED_BACKGROUND);

    // Panel
    draw_panel(PANEL_NX * W, PANEL_NY * H, PANEL_NW * W, PANEL_NH * H);

    // you died
    const float tx = W * 0.5f;
    const float ty = H * TITLE_NY;
    rs->draw_text_screen_space("You Died", "SourceSansPro-Regular", tx + 2.f, ty - 2.f, 1.5f, DARK_BARK);
    rs->draw_text_screen_space("You Died", "SourceSansPro-Regular", tx, ty, 1.5f, BLOODIED_GOLD);

    // random death message
    if (!death_messages.empty()) {
        const std::string& msg = death_messages[death_message_idx];
        const float mx = W * 0.5f;
        const float my = H * SUBTITLE_NY;
        rs->draw_text_screen_space(msg, "SourceSansPro-Regular", mx + 1.f, my - 1.f, 0.5f, DARK_BARK);
        rs->draw_text_screen_space(msg, "SourceSansPro-Regular", mx, my, 0.5f, PARCHMENT_GOLD);
    }

    // press any key
    const float sx = W * 0.5f;
    const float sy = H * HINT_NY;
    rs->draw_text_screen_space("Press any key to respawn", "SourceSansPro-Regular", sx + 1.f, sy - 1.f, 0.5f,
                               DARK_BARK);
    rs->draw_text_screen_space("Press any key to respawn", "SourceSansPro-Regular", sx, sy, 0.5f, PARCHMENT_GOLD);
}

void DeathScreen::on_button_click(const std::string& label) {
    // stub
}
