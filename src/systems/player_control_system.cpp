#include "player_control_system.hpp"

#include <optional>
#include <unordered_map>
#include <vector>

#include "core/common.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "core/world_init.hpp"
#include "notification_system.hpp"
#include "render/sprite_handler.hpp"
#include "render/ui/base_window.hpp"
#include "tween/keyframes.hpp"

void PlayerControlSystem::initialize(const int a_priority) {
    key_listener_id = on_key_pressed.listen(this, &PlayerControlSystem::on_key);
    mouse_button_listener_id = on_mouse_button.listen(this, &PlayerControlSystem::on_click);
    scroll_listener_id = ::on_scroll.listen(this, &PlayerControlSystem::on_scroll);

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
    if (scroll_listener_id != -1) {
        ::on_scroll.remove(scroll_listener_id);
        scroll_listener_id = -1;
    }
}

std::string PlayerControlSystem::get_system_name() {
    return "PlayerControlSystem";
}

void PlayerControlSystem::step(const float dt) {
    handle_movement();
    handle_interact();
    attack_cooldown_ms -= dt;
}

void PlayerControlSystem::handle_movement() {
    auto& motion = g_player.motion();
    vec2& velocity = motion.velocity;

    // Calculate the direction based on the 4 direction information
    const vec2 direction(static_cast<float>(right) + static_cast<float>(left) * -1.f,
                         static_cast<float>(forward) + static_cast<float>(backward) * -1.f);
    const vec2 new_direction = normalize(direction);

    // Player is moving
    if (right || left || forward || backward) {
        last_direction = new_direction;
    }

    // Calculate max and step velocity based on the unit vector
    const vec2 max_velocity = GlobalPlayer::MAX_VELOCITY * new_direction;
    const vec2 step_velocity = MOTION_STEP_AMOUNT * new_direction;

    // Update velocity with clamping
    velocity.x = clamp(velocity.x + step_velocity.x, -max_velocity.x, max_velocity.x);
    velocity.y = clamp(velocity.y + step_velocity.y, -max_velocity.y, max_velocity.y);

    // Only triggers if both of them are zero or one
    if (!(forward ^ backward)) {
        // Multiply direction with speed -> direction
        velocity.y = sign(velocity.y) * min(0.f, (abs(velocity.y) - step_velocity.y));
    }

    // Same as above
    if (!(left ^ right)) {
        velocity.x = sign(velocity.x) * min(0.f, (abs(velocity.x) - step_velocity.x));
    }

    // Create the hell switch case for temporary texture swapping
    const int walk_state = (forward << 3) | (backward << 2) | (left << 1) | right;
    const int FORWARD = 8, BACKWARD = 4, LEFT = 2, RIGHT = 1;
    auto& sprite = registry.sprites.get(g_player.entity());
    const std::unordered_map<int, int> walk_state_to_channel{
        {FORWARD, 0},  {FORWARD | RIGHT, 1}, {RIGHT, 2}, {BACKWARD | RIGHT, 3},
        {BACKWARD, 4}, {BACKWARD | LEFT, 5}, {LEFT, 6},  {FORWARD | LEFT, 7}};

    if (walk_state_to_channel.count(walk_state)) {
        SpriteHandler::set_channel_of_sprite(sprite, walk_state_to_channel.at(walk_state));
    }

    const float velocity_mag = length2(velocity);
    if (velocity_mag < 1e-6 && registry.animates.has(g_player.entity())) {
        registry.animates.remove(g_player.entity());
        SpriteHandler::set_texture_of_sprite(sprite, "character/character_orange", -1, 0);
    } else if (velocity_mag >= 1e-6 && !registry.animates.has(g_player.entity())) {
        SpriteHandler::set_texture_of_sprite(sprite, "character/character_orange_walking");
        registry.animates.emplace(g_player.entity(), FOOTSTEP_PERIOD_MS, true);
    }
}

void PlayerControlSystem::handle_attack() {
    // Only attack if the active slot holds a tool
    const auto& slots = g_player.equipable_slots;
    if (active_slot >= static_cast<int>(slots.size())) {
        return;
    }

    const ItemType item = slots[active_slot];
    const auto& tool = item_definitions[static_cast<size_t>(item)].tool_definition.get();

    if (attack_cooldown_ms <= 0.f) {
        const float attack_angle_deg = degrees(atan(last_direction.y, last_direction.x));
        const vec2 attack_pos = g_player.transform().position;
        const Entity attack;
        registry.transforms.emplace(attack, attack_pos, attack_angle_deg, vec2(tool->range, 1.0f));
        registry.deadlys.insert(attack, {tool->damage, tool->allowed_items, tool->allowed_creatures, false});
        // Only allow the projectile to live for one frame
        registry.lifespans.insert(attack, {0.f});
        attack_cooldown_ms = tool->cooldown_ms;

        // Trigger sprite is required for an aabb
        auto trigger_sprite = SpriteHandler::create_sprite("trigger", LayerType::EFFECTS, Anchors::LEFT);
        registry.sprites.insert(attack, trigger_sprite);
        const vec2 trigger_world_size = trigger_sprite.texture.get_size();

        auto& collider = registry.colliders.emplace(attack);
        auto aabb = AABB();
        aabb.block_movement = false;
        // Ensure the aabb matches the trigger position
        aabb.top_left = {0.f, trigger_world_size.y / 2.f};
        aabb.top_right = {trigger_world_size.x, trigger_world_size.y / 2.f};
        aabb.bottom_left = {0.f, -trigger_world_size.y / 2.f};
        aabb.bottom_right = {trigger_world_size.x, -trigger_world_size.y / 2.f};
        collider.box = aabb;

        // Add a small velocity to the projectile so its physics simulated for collisions (hack)
        registry.motions.emplace(attack, vec2(1e-2f, 0.f));

        // Add attack animation
        auto slash_entity = Entity();
        registry.sprites.insert(slash_entity, SpriteHandler::create_sprite("slash", LayerType::EFFECTS));
        registry.transforms.emplace(slash_entity, slash_entity, g_player.entity(),
                                    last_direction * (tool->range + TILE_SIZE / 4.f), degrees(attack_angle_deg) - 90.f,
                                    vec2(1.f), g_player.transform());
        registry.animates.emplace(slash_entity, 25.f, false);
        registry.lifespans.insert(slash_entity, {200.f});

        // Play the swipe sound
        SoundEngine::get_instance()->play_sound_random("attack/swipe", 0.4);
    }
}

void PlayerControlSystem::handle_interact() {
    if (!interact || !can_pickup) {
        return;
    }

    if (registry.nearests.size() == 0) {
        return;
    }

    const Entity& nearest_entity = registry.nearests.entities.front();

    if (registry.items.has(nearest_entity)) {
        auto& [type, count] = registry.items.get(nearest_entity);
        if (g_player.add_items(type, 1)) {
            // Create a tween animation for picking up an item
            const std::vector<Keyframe>& keyframes = TweenKeyframes::float_and_fade(2000.f, vec2(0.f, 10.f));
            create_tween_entity(nearest_entity, true, keyframes);

            // Handle rest of the logic
            const auto& item = item_definitions[type];
            logger.info("Player picked up item: %.*s", static_cast<int>(item.clean_name.size()),
                        item.clean_name.data());
            SoundEngine::get_instance()->play_sound_random_positional(
                "pickup", registry.transforms.get(nearest_entity).position, 50.f, 0.2f);
            // Remove the picked up entity
            registry.remove_all_components_of(nearest_entity);
            can_pickup = false;

            NotificationSystem::create_notification(std::string(item.clean_name));
        }
    } else {
        logger.info("Player interacted with entity %d", nearest_entity.id());
        registry.interacteds.emplace(nearest_entity);
        can_pickup = false;
    }
}

void PlayerControlSystem::on_key(const int key, int, const int action, int) {
    if (action != GLFW_PRESS && action != GLFW_RELEASE) {
        return;
    }
    const bool pressed = action == GLFW_PRESS;

    switch (key) {
        case GLFW_KEY_1:
            if (pressed) {
                active_slot = 0;
            }
            logger.debug("Active slot changed to 0");
            break;
        case GLFW_KEY_2:
            if (pressed) {
                active_slot = 1;
            }
            logger.debug("Active slot changed to 1");
            break;
        case GLFW_KEY_3:
            if (pressed) {
                active_slot = 2;
            }
            logger.debug("Active slot changed to 2");
            break;
        case GLFW_KEY_W:
            forward = pressed;
            logger.debug("W key %s", pressed ? "pressed" : "released");
            break;
        case GLFW_KEY_S:
            backward = pressed;
            logger.debug("S key %s", pressed ? "pressed" : "released");
            break;
        case GLFW_KEY_A:
            left = pressed;
            logger.debug("A key %s", pressed ? "pressed" : "released");
            break;
        case GLFW_KEY_D:
            right = pressed;
            logger.debug("D key %s", pressed ? "pressed" : "released");
            break;
        case GLFW_KEY_E:
            interact = pressed;
            if (!pressed) {
                can_pickup = true;  // We can only pick up one item per keypress
            }
            logger.debug("E key %s", pressed ? "pressed" : "released");
            break;
        default:
            break;
    }
}

void PlayerControlSystem::on_click(const int button, const int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        handle_attack();
    }
}

void PlayerControlSystem::on_scroll(const double /*xoffset*/, const double yoffset) {
    // only allow scrolling when no window in open
    if (!BaseWindow::any_window_open()) {
        // yoffset > 0 means scroll up -> go to previous slot
        // yoffset < 0 means scroll down -> go to next slot
        if (yoffset > 0.0) {
            active_slot = (active_slot - 1 + GlobalPlayer::NUM_HOTBAR_SLOTS) % GlobalPlayer::NUM_HOTBAR_SLOTS;
        } else if (yoffset < 0.0) {
            active_slot = (active_slot + 1) % GlobalPlayer::NUM_HOTBAR_SLOTS;
        }

        logger.debug("Active slot changed to %d", active_slot);
    }
}

int PlayerControlSystem::get_active_slot() const {
    return active_slot;
}
