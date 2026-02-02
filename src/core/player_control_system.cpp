#include "player_control_system.hpp"

#include <GLFW/glfw3.h>

#include "event.hpp"

PlayerControlSystem::PlayerControlSystem() {
    key_listener_id = on_key_pressed.listen(this, &PlayerControlSystem::move);
    mouse_button_listener_id =
        on_mouse_button.listen(this, &PlayerControlSystem::attack);
}

PlayerControlSystem::~PlayerControlSystem() {
    if (key_listener_id != -1) {
        on_key_pressed.remove(key_listener_id);
    }
    if (mouse_button_listener_id != -1) {
        on_mouse_button.remove(mouse_button_listener_id);
    }
}

std::string PlayerControlSystem::get_system_name() {
    return "PlayerControlSystem";
}

void PlayerControlSystem::step(float dt) {
    (void)dt;
}

void PlayerControlSystem::move(int key, int, int action, int) {
    if (action != GLFW_PRESS && action != GLFW_REPEAT) {
        return;
    }

    switch (key) {
        case GLFW_KEY_W: {
        }
        case GLFW_KEY_S: {
        }
        case GLFW_KEY_A: {
        }
        case GLFW_KEY_D: {
        }
        default:
            return;
    }
}

void PlayerControlSystem::attack(int button, int action, int) {
    if (action != GLFW_PRESS && action != GLFW_REPEAT) {
        return;
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT) {
    }
}
