#include "controls_screen.hpp"

#include <algorithm>

#include "core/game.hpp"
#include "systems/render_system.hpp"

namespace {

const float PANEL_NX = 0.50f;
const float PANEL_NY = 0.50f;
const float PANEL_NW = 0.55f;
const float PANEL_NH = 0.85f;

const float ZONE_TITLE = 0.12f;
const float ZONE_TABS = 0.10f;
const float ZONE_BACK = 0.12f;

const float TS_TITLE_F = 1.0f;
const float TS_BUTTON_F = 1.0f;
const float TS_HEADER_F = 0.80f;
const float TS_LIST_F = 0.70f;

const float KEY_COL_WIDTH_FRAC = 0.25f;
const float SIDE_PAD_F = 0.08f;
}  // namespace

struct PanelLayout {
    float px, py, pw, ph;
    float left, right, top, bot;
    float ts_title, ts_button, ts_header, ts_list;
    float line_h, side_pad, list_x, list_w;
    float title_y, tab_y, tab_w, tab_h, back_y, back_w, back_h;
    float header_y, divider_y, list_top, list_bot;
    float col_key_x, col_act_x;
};

PanelLayout ControlsScreen::make_layout(float W, float H) {
    PanelLayout l;
    l.pw = PANEL_NW * W;
    l.ph = PANEL_NH * H;
    l.px = PANEL_NX * W;
    l.py = PANEL_NY * H;
    l.left = l.px - l.pw * 0.5f;
    l.right = l.px + l.pw * 0.5f;
    l.top = l.py + l.ph * 0.5f;
    l.bot = l.py - l.ph * 0.5f;

    l.ts_title = TS_TITLE_F;
    l.ts_button = TS_BUTTON_F;
    l.ts_header = TS_HEADER_F;
    l.ts_list = TS_LIST_F;

    l.line_h = 38.0f;
    l.side_pad = l.pw * SIDE_PAD_F;
    l.list_x = l.left + l.side_pad;
    l.list_w = l.pw - (l.side_pad * 2.0f);

    // col positions
    const float key_col_w = l.list_w * KEY_COL_WIDTH_FRAC;
    l.col_key_x = l.list_x + key_col_w * 0.5f;
    l.col_act_x = l.list_x + key_col_w + (l.list_w - key_col_w) * 0.5f;

    l.title_y = l.top - l.ph * (ZONE_TITLE * 0.5f);
    l.tab_y = l.top - l.ph * (ZONE_TITLE + ZONE_TABS * 0.5f);
    l.tab_w = l.list_w * 0.45f;
    l.tab_h = l.ph * ZONE_TABS * 0.65f;

    l.back_y = l.bot + l.ph * (ZONE_BACK * 0.5f);
    l.back_w = l.list_w * 0.40f;
    l.back_h = l.ph * ZONE_BACK * 0.55f;

    const float content_top = l.top - l.ph * (ZONE_TITLE + ZONE_TABS);
    const float content_bot = l.bot + l.ph * ZONE_BACK;

    l.header_y = content_top - 30.0f;
    l.divider_y = l.header_y - 20.0f;
    l.list_top = l.divider_y - 30.0f;
    l.list_bot = content_bot + 10.0f;

    return l;
}

ControlsScreen::ControlsScreen() {
    logger = Logger("ControlsScreen", LoggerCategory::Core);
    buttons = {
        {"Back", 0.f, 0.f, 0.f, 0.f},
        {"Keyboard", 0.f, 0.f, 0.f, 0.f},
        {"Mouse", 0.f, 0.f, 0.f, 0.f},
    };
    load_controls_from_json();
}

bool ControlsScreen::is_active() const {
    return visible;
}

void ControlsScreen::update_button_layout() {
    auto* rs = RenderSystem::get_instance();
    const auto W = static_cast<float>(rs->get_logical_width());
    const auto H = static_cast<float>(rs->get_logical_height());
    const auto l = make_layout(W, H);

    buttons[0].nx = l.px / W;
    buttons[0].ny = l.back_y / H;
    buttons[0].nw = l.back_w / W;
    buttons[0].nh = l.back_h / H;

    const float tab_offset = l.tab_w * 0.55f;
    buttons[1].nx = (l.px - tab_offset) / W;
    buttons[1].ny = l.tab_y / H;
    buttons[1].nw = l.tab_w / W;
    buttons[1].nh = l.tab_h / H;

    buttons[2].nx = (l.px + tab_offset) / W;
    buttons[2].ny = l.tab_y / H;
    buttons[2].nw = l.tab_w / W;
    buttons[2].nh = l.tab_h / H;
}

void ControlsScreen::load_controls_from_json() {
    control_tabs.clear();
    const std::string path = config_path("controls.json");
    try {
        Config cfg(path);
        ControlsTab kb;
        kb.title = "Keyboard";
        kb.bindings = cfg.get<std::vector<ControlBinding>>("keyboard");
        control_tabs.push_back(kb);
        ControlsTab ms;
        ms.title = "Mouse";
        ms.bindings = cfg.get<std::vector<ControlBinding>>("mouse");
        control_tabs.push_back(ms);
    } catch (...) {
        logger.error("Failed to load controls JSON.");
    }
}

void ControlsScreen::show() {
    visible = true;
    pending_hide = false;
    scroll_offset = 0.f;
    update_button_layout();
    register_listeners();
    if (key_listener_id == -1) {
        key_listener_id = on_key_pressed.listen(this, &ControlsScreen::handle_key);
    }
}

void ControlsScreen::hide() {
    pending_hide = true;
}

void ControlsScreen::update(float /*dt*/) {
    if (pending_hide) {
        visible = false;
        pending_hide = false;
        unregister_listeners();
        if (key_listener_id != -1) {
            on_key_pressed.remove(key_listener_id);
            key_listener_id = -1;
        }
        return;
    }
    if (visible) {
        update_button_layout();
    }
}

void ControlsScreen::draw() {
    if (!visible) {
        return;
    }

    auto* rs = RenderSystem::get_instance();
    const auto W = static_cast<float>(rs->get_window_width());
    const auto H = static_cast<float>(rs->get_window_height());
    const auto l = make_layout(W, H);

    rs->draw_rect_screen_space(W * 0.5f, H * 0.5f, W, H, {0, 0, 0, 200});
    draw_panel(l.px, l.py, l.pw, l.ph);

    // title
    rs->draw_text_screen_space("CONTROLS", "SourceSansPro-Regular", l.px, l.title_y, l.ts_title, PARCHMENT_GOLD);

    // buttons and back
    for (int i = 0; i < static_cast<float>(buttons.size()); ++i) {
        const auto& b = buttons[i];
        const bool active = (i > 0) && (current_tab == (i - 1));
        draw_button_rect(b.nx * W, b.ny * H, b.nw * W, b.nh * H, b.hovered || active);
        rs->draw_text_screen_space(b.label, "SourceSansPro-Regular", b.nx * W, b.ny * H, l.ts_button, PARCHMENT_GOLD);
    }

    // headers
    rs->draw_text_screen_space("KEY", "SourceSansPro-Regular", l.col_key_x, l.header_y, l.ts_header, WALNUT_BROWN);
    rs->draw_text_screen_space("ACTION", "SourceSansPro-Regular", l.col_act_x, l.header_y, l.ts_header, WALNUT_BROWN);
    rs->draw_rect_screen_space(l.px, l.divider_y, l.list_w, 2.f, WALNUT_BROWN);

    // list
    if (current_tab < static_cast<float>(control_tabs.size())) {
        const auto& tab = control_tabs[current_tab];
        float cur_y = l.list_top;
        for (const auto& binding : tab.bindings) {
            if (cur_y < l.list_bot) {
                break;
            }

            rs->draw_text_screen_space(binding.key, "SourceSansPro-Regular", l.col_key_x, cur_y, l.ts_list,
                                       PARCHMENT_GOLD);
            rs->draw_text_screen_space(binding.action, "SourceSansPro-Regular", l.col_act_x, cur_y, l.ts_list,
                                       PARCHMENT_GOLD);

            cur_y -= l.line_h;
        }
    }
}

void ControlsScreen::handle_key(int key, int, int action, int) {
    if (visible && action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE) {
        hide();
    }
}

void ControlsScreen::on_button_click(const std::string& label) {
    if (label == "Back") {
        hide();
    } else if (label == "Keyboard") {
        current_tab = 0;
    } else if (label == "Mouse") {
        current_tab = 1;
    }
}
