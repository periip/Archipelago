#include "systems/start_screen_system.hpp"

#include <fstream>

#include "core/ecs/components.hpp"
#include "core/event.hpp"
#include "core/game.hpp"
#include "render/utilities.hpp"
#include "systems/render_system.hpp"

StartScreenSystem::~StartScreenSystem() {
    if (mouse_move_id != -1) {
        on_mouse_move.remove(mouse_move_id);
    }
    if (mouse_click_id != -1) {
        on_mouse_button.remove(mouse_click_id);
    }
}

void StartScreenSystem::initialize(int a_priority) {
    buttons = {
        {"NEW GAME", 0.50f, 0.46f, 0.28f, 0.08f},
        {"LOAD GAME", 0.50f, 0.57f, 0.28f, 0.08f},
        {"SETTINGS", 0.50f, 0.68f, 0.28f, 0.08f},
    };

    mouse_move_id = on_mouse_move.listen(this, &StartScreenSystem::handle_mouse_move);
    mouse_click_id = on_mouse_button.listen(this, &StartScreenSystem::handle_mouse_click);
    GameSystem::initialize(a_priority);
}

void StartScreenSystem::draw_button_rect(float cx, float cy, float bw, float bh, bool hovered) {
    auto* rs = RenderSystem::get_instance();

    Sprite rect_sprite;
    rect_sprite.texture = rs->query_texture("rectangle");
    rect_sprite.layer = LayerType::UI;
    rect_sprite.channel = 0;
    rect_sprite.frame = 0;
    rect_sprite.anchor = {0.5f, 0.5f};

    Transform tf;
    tf.position = {cx, cy};
    tf.scale = {bw, bh};
    tf.rotation = 0.f;

    const mat4 model = to_model_matrix(tf);
    const mat4 view = mat4(1.f);
    const mat4 projection = glm::ortho(0.f, static_cast<float>(rs->get_window_width()), 0.f,
                                       static_cast<float>(rs->get_window_height()), -1.f, 1.f);

    const vec4 normal_color = {0.22f, 0.15f, 0.08f, 0.85f};
    const vec4 hovered_color = {0.38f, 0.26f, 0.12f, 0.95f};

    rs->render_sprite_public(rect_sprite, model, view, projection, hovered ? hovered_color : normal_color);
}

void StartScreenSystem::step(float dt) {
    if (Game::get_instance()->state != Game::State::START_SCREEN) {
        return;
    }

    auto* rs = RenderSystem::get_instance();
    float W = static_cast<float>(rs->get_window_width());
    float H = static_cast<float>(rs->get_window_height());

    // background
    rs->draw_fullscreen_texture("start_screen");

    // Buttons
    for (auto& b : buttons) {
        float cx = b.nx * W;
        float cy = b.ny * H;
        float bw = b.nw * W;
        float bh = b.nh * H;

        draw_button_rect(cx, cy, bw, bh, b.hovered);

        rs->draw_text_screen_space(b.label, "SourceSansPro-Regular", cx, cy, 0.45f, {0.95f, 0.88f, 0.60f, 1.f});
    }
}


bool StartScreenSystem::hit_test(const StartButton& b, float mx, float my) const {
    auto* rs = RenderSystem::get_instance();
    float cx = b.nx * rs->get_window_width();
    float cy = b.ny * rs->get_window_height();
    float hw = b.nw * rs->get_window_width() * 0.5f;
    float hh = b.nh * rs->get_window_height() * 0.5f;
    return mx >= cx - hw && mx <= cx + hw && my >= cy - hh && my <= cy + hh;
}

void StartScreenSystem::handle_mouse_move(double mx, double my) {
    if (Game::get_instance()->state != Game::State::START_SCREEN) {
        return;
    }
    for (auto& b : buttons) {
        b.hovered = hit_test(b, static_cast<float>(mx), static_cast<float>(my));
    }
}

void StartScreenSystem::handle_mouse_click(int btn, int action, int mods) {
    if (Game::get_instance()->state != Game::State::START_SCREEN) {
        return;
    }
    if (btn != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_RELEASE) {
        return;
    }
    double mx, my;
    glfwGetCursorPos(RenderSystem::get_instance()->get_window(), &mx, &my);
    my = RenderSystem::get_instance()->get_window_height() - my;  // flip Y
    for (auto& b : buttons) {
        if (hit_test(b, static_cast<float>(mx), static_cast<float>(my))) {
            handle_click(b.label);
            return;
        }
    }
}

void StartScreenSystem::handle_click(const std::string& label) {
    if (label == "NEW GAME") {
        WorldSystem::start_new_game();
    } else if (label == "LOAD GAME") {
        // TODO
    } else if (label == "SETTINGS") {
        // TODO
    }
}
