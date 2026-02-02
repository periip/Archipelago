#include "../systems/player_control_system.hpp"

#include <../../ext/glfw/include/GLFW/glfw3.h>

#include "../core/event.hpp"

void PlayerControlSystem::initialize(const int a_priority) {
    key_listener_id = on_key_pressed.listen(this, &PlayerControlSystem::move);
    mouse_button_listener_id =
        on_mouse_button.listen(this, &PlayerControlSystem::attack);

    GameSystem::initialize(a_priority);

    logger.info("Successfully initialized PlayerControlSystem");
}

PlayerControlSystem::~PlayerControlSystem() {
    if (key_listener_id != -1) {
        on_key_pressed.remove(key_listener_id);
        key_listener_id = -1;
    }
    if (mouse_button_listener_id != -1) {
        on_mouse_button.remove(mouse_button_listener_id);
        mouse_button_listener_id = -1;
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
