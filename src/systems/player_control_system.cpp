#include "player_control_system.hpp"

#include <vector>

#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/format.hpp"
#include "core/glad.hpp"
#include "core/player.hpp"
#include "render_system.hpp"
#include "tween/keyframe.hpp"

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
    Entity e = g_player.entity();
    auto& motion = g_player.motion();

    WorldObject& wm = registry.world_objects.get(e);
    Movement& m = registry.movings.get(e);
    vec2& velocity = m.velocity;

    // Calculate the direction based on the 4 direction information
    vec2 direction((float)right + (float)left * -1.f,
                   (float)forward + (float)backward * -1.f);
    direction = normalize(direction);

    // Calculate max and step velocity based on the unit vector
    vec2 max_velocity = GlobalPlayer::MAX_VELOCITY * direction;
    vec2 step_velocity = MOTION_STEP_AMOUNT * direction;

    // Update velocity with clamping
    velocity.x =
        clamp(velocity.x + step_velocity.x, -max_velocity.x, max_velocity.x);
    velocity.y =
        clamp(velocity.y + step_velocity.y, -max_velocity.y, max_velocity.y);

    // Only triggers if both of them are zero or one
    if (!(forward ^ backward)) {
        // Multiply direction with speed -> direction
        velocity.y =
            sign(velocity.y) * min(0.f, (abs(velocity.y) - step_velocity.y));
    }

    // Same as above
    if (!(left ^ right)) {
        velocity.x =
            sign(velocity.x) * min(0.f, (abs(velocity.x) - step_velocity.x));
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
            if (g_player.add_items(type, 1)) {
                // Create a tween animation for picking up an item
                const std::vector<Keyframe>& keyframes = {
                    Keyframe(),
                    Keyframe(2000.f, vec3(0.f, 50.f, 0.f), vec3(2.f), vec3(0.f),
                             vec4(vec3(1.f), 0.f))};
                auto tween_entity = Entity();
                registry.textures.emplace(tween_entity,
                                          registry.textures.get(entity));
                registry.motions.emplace(tween_entity,
                                         g_player.motion().position);
                registry.tweens.emplace(tween_entity, true, keyframes);

                // Handle rest of the logic
                const auto& item = item_definitions[type];
                logger.info(format("Player picked up item: %.*s",
                                   static_cast<int>(item.clean_name.size()),
                                   item.clean_name.data()));
                // Remove the picked up entity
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
