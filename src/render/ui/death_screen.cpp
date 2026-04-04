#include "death_screen.hpp"

#include "core/config.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "core/utilities.hpp"
#include "systems/render_system.hpp"

namespace {
const float PANEL_NX = 0.5f;
const float PANEL_NY = 0.81f;
const float PANEL_NW = 0.36f;
const float PANEL_NH = 0.22f;

const float TITLE_NY = 0.87f;
const float SUBTITLE_NY = 0.81f;
const float HINT_NY = 0.76f;
}  // namespace

DeathScreen::DeathScreen() {
    logger = Logger("DeathScreen", LoggerCategory::Render);

    const std::string path = config_path("death_messages.json");
    try {
        Config cfg(path);
        death_messages = cfg.get<std::vector<std::string>>("messages");
    } catch (...) {
        death_messages.emplace_back("Darkness takes you.");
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
    const auto W = static_cast<float>(rs->get_window_width());
    const auto H = static_cast<float>(rs->get_window_height());

    const float reference_height = 1080.0f;
    const float base_scale = H / reference_height;

    rs->draw_rect_screen_space(W * 0.5f, H * 0.5f, W, H, DIMED_BACKGROUND);

    // dim
    draw_panel(PANEL_NX * W, PANEL_NY * H, PANEL_NW * W, PANEL_NH * H);

    // you died
    const float tx = W * 0.5f;
    const float ty = H * TITLE_NY;
    const float title_size = 1.5f * base_scale;
    const float title_offset = 2.0f * base_scale;

    // shadow
    rs->draw_text_screen_space("You Died", "SourceSansPro-Regular", tx + title_offset, ty - title_offset, title_size,
                               DARK_BARK);
    // text
    rs->draw_text_screen_space("You Died", "SourceSansPro-Regular", tx, ty, title_size, BLOODIED_GOLD);

    // death message
    if (!death_messages.empty()) {
        const std::string& msg = death_messages[death_message_idx];
        const float mx = W * 0.5f;
        const float my = H * SUBTITLE_NY;
        const float msg_size = 0.5f * base_scale;
        const float msg_offset = 1.0f * base_scale;

        rs->draw_text_screen_space(msg, "SourceSansPro-Regular", mx + msg_offset, my - msg_offset, msg_size, DARK_BARK);

        rs->draw_text_screen_space(msg, "SourceSansPro-Regular", mx, my, msg_size, PARCHMENT_GOLD);
    }

    // any key
    const float sx = W * 0.5f;
    const float sy = H * HINT_NY;
    const float hint_size = 0.7f * base_scale;
    const float hint_offset = 1.0f * base_scale;

    rs->draw_text_screen_space("Press any key to respawn", "SourceSansPro-Regular", sx + hint_offset, sy - hint_offset,
                               hint_size, DARK_BARK);
    rs->draw_text_screen_space("Press any key to respawn", "SourceSansPro-Regular", sx, sy, hint_size, PARCHMENT_GOLD);
}

void DeathScreen::on_button_click(const std::string& /*label*/) {
    // stub
}
