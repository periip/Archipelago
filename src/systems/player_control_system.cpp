#include "player_control_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/format.hpp"
#include "core/glad.hpp"
#include "core/player.hpp"

void PlayerControlSystem::initialize(const int a_priority) {
    key_listener_id = on_key_pressed.listen(this, &PlayerControlSystem::on_key);
    mouse_button_listener_id =
        on_mouse_button.listen(this, &PlayerControlSystem::on_click);

    g_player.initialize();

    GameSystem::initialize(a_priority);

    logger = Logger("PlayerControlSystem", LoggerCategory::System);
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
    handle_movement();
    handle_attack();
    handle_interact();
}

void PlayerControlSystem::handle_movement() {
    auto& motion = g_player.motion();
    vec2& velocity = motion.velocity;

    if (forward) {
        velocity.y = std::min(GlobalPlayer::MAX_VELOCITY,
                              velocity.y + MOTION_STEP_AMOUNT);
    }
    if (backward) {
        velocity.y = std::max(-GlobalPlayer::MAX_VELOCITY,
                              velocity.y - MOTION_STEP_AMOUNT);
    }
    if (right) {
        velocity.x = std::min(GlobalPlayer::MAX_VELOCITY,
                              velocity.x + MOTION_STEP_AMOUNT);
    }
    if (left) {
        velocity.x = std::max(-GlobalPlayer::MAX_VELOCITY,
                              velocity.x - MOTION_STEP_AMOUNT);
    }

    // Return the player to still in the y direction when they are not inputting
    // forward or backwards
    if (!forward && !backward) {
        if (velocity.y > 0.f) {
            velocity.y = std::max(0.f, velocity.y - MOTION_STEP_AMOUNT);
        } else {
            velocity.y = std::min(0.f, velocity.y + MOTION_STEP_AMOUNT);
        }
    }

    if (!right && !left) {
        if (velocity.x > 0.f) {
            velocity.x = std::max(0.f, velocity.x - MOTION_STEP_AMOUNT);
        } else {
            velocity.x = std::min(0.f, velocity.x + MOTION_STEP_AMOUNT);
        }
    }
}

void PlayerControlSystem::handle_attack() {
    if (!attack) {
        return;
    }
}

void PlayerControlSystem::handle_interact() {
    if (!interact || !can_pickup) {
        return;
    }

    for (int i = 0; i < registry.interactables.components.size(); ++i) {
        auto& [nearby] = registry.interactables.components[i];
        if (!nearby) {
            continue;
        }

        Entity entity = registry.interactables.entities[i];

        if (registry.items.has(entity)) {
            auto& [type] = registry.items.get(entity);
            const ItemDefinition& item = item_definitions[type];
            auto& inventory = g_player.inventory();
            auto& inventory_items = inventory.items;

            bool picked_up = false;
            if (inventory_items.find(type) != inventory_items.end()) {
                // The player already has a stack of this item
                if (inventory_items[type] < item.max_stack) {
                    inventory_items[type] += 1;
                    picked_up = true;
                }
            } else {
                if (inventory.used_stacks < inventory.max_stacks) {
                    // Add this item to the players inventory
                    inventory_items[type] = 1;
                    inventory.used_stacks += 1;
                    picked_up = true;
                }
            }

            if (picked_up) {
                logger.info(format("Player picked up item: %.*s", static_cast<int>(item.clean_name.size()), item.clean_name.data()));
                // Remove the picked up entity TODO: Why doesn't this remove????
                registry.remove_all_components_of(entity);
                can_pickup = false;
                break;
            }
        }
    }
}

void PlayerControlSystem::on_key(const int key, int, const int action, int) {
    if (action != GLFW_PRESS && action != GLFW_RELEASE) {
        return;
    }
    const bool pressed = action == GLFW_PRESS;

    switch (key) {
        case GLFW_KEY_W:
            forward = pressed;
            logger.info(format("W key %s", pressed ? "pressed" : "released"));
            break;
        case GLFW_KEY_S:
            backward = pressed;
            logger.info(format("S key %s", pressed ? "pressed" : "released"));
            break;
        case GLFW_KEY_A:
            left = pressed;
            logger.info(format("A key %s", pressed ? "pressed" : "released"));
            break;
        case GLFW_KEY_D:
            right = pressed;
            logger.info(format("D key %s", pressed ? "pressed" : "released"));
            break;
        case GLFW_KEY_E:
            interact = pressed;
            if (!pressed) {
                can_pickup = true;  // We can only pick up one item per keypress
            }
            logger.info(format("E key %s", pressed ? "pressed" : "released"));
        default:
            return;
    }
}

void PlayerControlSystem::on_click(const int button, const int action, int) {
    if (action != GLFW_PRESS && action != GLFW_RELEASE) {
        return;
    }
    const bool pressed = action == GLFW_PRESS;

    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        attack = pressed;
    }
}

bool PlayerControlSystem::is_left() {
    return left;
}

bool PlayerControlSystem::is_right() {
    return right;
}

bool PlayerControlSystem::is_backward() {
    return backward;
}

bool PlayerControlSystem::is_forward() {
    return forward;
}

