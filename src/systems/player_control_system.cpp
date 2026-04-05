#include "player_control_system.hpp"

#include "core/common.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "core/world_init.hpp"
#include "creatures/creatures_system.hpp"
#include "notification_system.hpp"
#include "render/animation_state_handler.hpp"
#include "render/sprite_handler.hpp"
#include "render/ui/base_window.hpp"
#include "render/ui/note_window.hpp"
#include "render_system.hpp"
#include "tween/keyframes.hpp"

namespace {
constexpr float MOTION_STEP_AMOUNT = 80.f;
constexpr float FOOTSTEP_PERIOD_MS = 333.f;
constexpr float SPRINT_MULTIPLIER = 1.5f;
}  // namespace

void PlayerControlSystem::initialize(const int a_priority) {
    key_listener_id = on_key_pressed.listen(this, &PlayerControlSystem::on_key);
    mouse_button_listener_id = on_mouse_button.listen(this, &PlayerControlSystem::on_click);
    scroll_listener_id = ::on_scroll.listen(this, &PlayerControlSystem::on_scroll);
    mouse_move_listener_id = ::on_mouse_move.listen(this, &PlayerControlSystem::on_mouse_move);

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
    if (g_player.dead()) {
        g_player.tick_death(dt);
        reset_input_state();
        return;
    }

    handle_movement();
    handle_interact();
    handle_footsteps();
    g_player.attack_cooldown_ms -= dt;
}

void PlayerControlSystem::handle_footsteps() {
    auto& footstep = registry.footsteps.get(g_player.entity());
    const auto& tile_layer = Map::get_instance()->get_tile_layer(g_player.transform().position);

    if (g_player.in_region("DesertMaze")) {
        footstep.sound_group_id = "player/stone";
        footstep.volume = 0.15f;
    } else if (tile_layer == "Sandstone") {
        footstep.sound_group_id = "player/gravel";
        footstep.volume = 0.15f;
    } else if (tile_layer == "DesertSand" || tile_layer == "Beach") {
        footstep.sound_group_id = "player/sand";
        footstep.volume = 0.1f;
    } else if (tile_layer == "Bridge" || tile_layer == "Stairs" || tile_layer == "Road") {
        footstep.sound_group_id = "player/wood";
        footstep.volume = 0.15f;
    } else if (tile_layer == "Dirt") {
        footstep.sound_group_id = "player/dirt";
        footstep.volume = 0.2f;
    } else {
        footstep.sound_group_id = "player/grass";
        footstep.volume = 0.3f;
    }
}

void PlayerControlSystem::handle_movement() {
    auto& motion = g_player.motion();
    vec2& velocity = motion.velocity;

    // Calculate the direction based on the 4 direction information
    const vec2 direction(static_cast<float>(right) + static_cast<float>(left) * -1.f,
                         static_cast<float>(forward) + static_cast<float>(backward) * -1.f);
    const vec2 new_direction = normalize(direction);

    // Player is moving
    const bool is_moving = right || left || forward || backward;
    if (is_moving) {
        g_player.last_direction = new_direction;
    }

    // Calculate max and step veGlobalPlayerlocity based on the unit vector
    vec2 max_velocity = GlobalPlayer::MAX_VELOCITY * new_direction;
    if (sprint && g_player.can_sprint) {
        max_velocity.x *= SPRINT_MULTIPLIER;
        max_velocity.y *= SPRINT_MULTIPLIER;
    }

    const vec2 step_velocity = MOTION_STEP_AMOUNT * new_direction;

    // Update velocity with clamping
    velocity.x = clamp(velocity.x + step_velocity.x, -max_velocity.x, max_velocity.x);
    velocity.y = clamp(velocity.y + step_velocity.y, -max_velocity.y, max_velocity.y);

    if (registry.particle_generator_groups.has(g_player.entity())) {
        for (auto& generator : registry.particle_generator_groups.get(g_player.entity()).generators) {
            if (generator.type == "FOOTSTEP_DUST") {
                if (!is_moving) {
                    continue;
                }
                generator.spawn_params.direction = -new_direction;

                // Custom offset values until we figure out y-sorting for effects
                if (backward) {
                    generator.spawn_params.offset_forward = 15.f;
                }
                if (forward) {
                    generator.spawn_params.offset_forward = 5.f;
                }
                if (right || left) {
                    generator.spawn_params.offset_forward = 10.f;
                }
            }
        }
    }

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
    auto animate = registry.animates.get_optional(g_player.entity());
    auto& sprite = registry.sprites.get(g_player.entity());

    const float velocity_mag = length2(velocity);
    if (animate.has_value()) {
        // We only pop stack when there are items inside the stack
        // For now, we assume that the player only has idle and walking animations
        if (velocity_mag < 1e-6 && animate.value().get().item_stack.size() > 1) {
            while (animate.value().get().item_stack.size() > 1) {
                AnimationStateHandler::pop_animate_item(animate.value(), sprite);
            }
        } else if (velocity_mag >= 1e-6 && animate.value().get().item_stack.size() == 1) {
            AnimationStateHandler::add_animate_item(animate.value(), sprite,
                                                    RenderSystem::get_instance()->query_texture(g_player.walk_path),
                                                    true, FOOTSTEP_PERIOD_MS, 0, 0);
        }
    }

    sync_player_facing_direction();
}

void PlayerControlSystem::handle_attack() {
    // Only attack if the active slot holds a tool
    const ItemType* item = g_player.active_hotbar_item();
    if (!item) {
        return;
    }

    const auto& tool = item_definitions[*item].tool_definition.get();

    if (!tool) {
        return;
    }

    if (g_player.attack_cooldown_ms <= 0.f) {
        const auto& velocity = g_player.motion().velocity;

        // If the player is not moving allow the mouse to override the direction
        if (abs(velocity.x) < 0.1f && abs(velocity.y) < 0.1f) {
            // Sync player facing direction based on the mouse position relative to the center of the screen
            // Calculate the unit vector between center of the screen and mouse position
            const int window_width = RenderSystem::get_instance()->get_window_width();
            const int window_height = RenderSystem::get_instance()->get_window_height();
            const vec2 screen_center = vec2(window_width, window_height) / 2.f;
            const vec2 mouse_pos = vec2(mouse_x_pos, mouse_y_pos);
            const vec2 unit_direction = normalize(vec2(mouse_pos.x - screen_center.x, screen_center.y - mouse_pos.y));

            // Round the unit vector to the nearest 8 directions
            const float angle = glm::degrees(std::atan2(unit_direction.y, unit_direction.x));
            const float rounded_angle = std::round(angle / 45.f) * 45.f;
            const float final_rad = glm::radians(rounded_angle);
            g_player.last_direction = vec2(std::cos(final_rad), std::sin(final_rad));

            sync_player_facing_direction();
        }

        // Creative attack deadlys
        const float attack_angle_deg = degrees(atan(g_player.last_direction.y, g_player.last_direction.x));

        create_attack_trigger(g_player.entity(), tool->damage, tool->range, tool->allowed_items,
                              tool->allowed_creatures, false, attack_angle_deg);
        g_player.attack_cooldown_ms = tool->cooldown_ms;

        // Add attack animation
        auto slash_entity = Entity();
        auto& sprite =
            registry.sprites.emplace(slash_entity, SpriteHandler::create_sprite("effects/slash", LayerType::EFFECTS));
        registry.transforms.emplace(slash_entity, slash_entity, g_player.entity(),
                                    g_player.last_direction * (tool->range * TILE_SIZE - TILE_SIZE / 2.f),
                                    degrees(attack_angle_deg) - 90.f, vec2(1.f), g_player.transform());
        auto& animate = registry.animates.emplace(slash_entity);
        AnimationStateHandler::add_animate_item(animate, sprite, false, 25.f);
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
    if (registry.resource_nodes.has(nearest_entity)) {
        return;
    }

    if (!Game::get_instance()->tutorial_goals[TutorialGoalId::RESTORE_STRENGTH].completed &&
        (!registry.npcs.has(nearest_entity) && !registry.note_items.has(nearest_entity) &&
         !registry.water_sources.has(nearest_entity))) {
        NotificationSystem::get_instance()->create_notification(
            "You feel too weak to pick this up. Maybe you should find something to eat.", "player");

        // Prevent the player from spamming the interact button and creating a notification every frame
        can_pickup = false;
        return;
    }

    if (registry.items.has(nearest_entity)) {
        auto& [type, count] = registry.items.get(nearest_entity);

        // notes should not be added in regular inventory
        if (type == "NOTE") {
            if (registry.note_items.has(nearest_entity)) {
                const auto& note_item = registry.note_items.get(nearest_entity);
                // g_player.add_note(note_item.note_name);
                if (g_player.add_note(note_item.note_name)) {
                    RenderSystem::get_instance()->get_ui().get_note_window().show_note(note_item.note_name);
                }
                create_tween_entity(nearest_entity, true, TweenKeyframes::float_and_fade(2000.f, vec2(0.f, 10.f)));
                SoundEngine::get_instance()->play_sound_random_positional(
                    "pickup", registry.transforms.get(nearest_entity).position, 50.f, 0.2f);
                NotificationSystem::create_notification("Note");
                registry.remove_all_components_of(nearest_entity);
                can_pickup = false;
            }
        } else if (interact && g_player.add_items(type, 1)) {
            // Create a tween animation for picking up an item
            create_tween_entity(nearest_entity, true, TweenKeyframes::float_and_fade(2000.f, vec2(0.f, 10.f)));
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
        const bool is_reusable = registry.reusables.has(nearest_entity);

        assert((!registry.interacteds.has(nearest_entity) || is_reusable) &&
               "Player cannot double re-interact with interacted entities");

        if (!registry.interacteds.has(nearest_entity)) {
            registry.interacteds.emplace(nearest_entity);
        }

        if (!registry.ground_nodes.has(nearest_entity) && !is_reusable) {
            can_pickup = false;
        }

        if (registry.chests.has(nearest_entity)) {
            SoundEngine::get_instance()->play_sound_positional(
                "interact/open_chest", registry.transforms.get(nearest_entity).position, 50.f, 0.5f);
        }
    }
    interact = false;
}

void PlayerControlSystem::on_key(const int key, int, const int action, int) {
    if (Game::get_instance()->state == Game::State::CUTSCENE) {
        return;
    }
    if (action != GLFW_PRESS && action != GLFW_RELEASE) {
        return;
    }
    const bool pressed = action == GLFW_PRESS;

    if (g_player.dead()) {
        return;
    }

    switch (key) {
        case GLFW_KEY_1:
            if (pressed) {
                g_player.active_hotbar_slot = 0;
            }
            logger.debug("Active slot changed to 0");
            break;
        case GLFW_KEY_2:
            if (pressed) {
                g_player.active_hotbar_slot = 1;
            }
            logger.debug("Active slot changed to 1");
            break;
        case GLFW_KEY_3:
            if (pressed) {
                g_player.active_hotbar_slot = 2;
            }
            logger.debug("Active slot changed to 2");
            break;
        case GLFW_KEY_4:
            if (pressed && g_player.num_hotbar_slots > 3) {
                g_player.active_hotbar_slot = 3;
            }
            logger.debug("Active slot changed to 3");
            break;
        case GLFW_KEY_5:
            if (pressed && g_player.num_hotbar_slots > 3) {
                g_player.active_hotbar_slot = 4;
            }
            logger.debug("Active slot changed to 4");
            break;
        case GLFW_KEY_6:
            if (pressed && g_player.num_hotbar_slots > 3) {
                g_player.active_hotbar_slot = 5;
            }
            logger.debug("Active slot changed to 5");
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
        case GLFW_KEY_F:
            if (action == GLFW_RELEASE && Game::get_instance()->state != Game::State::PAUSED) {
                RenderSystem::get_instance()->toggle_fps ^= 1;
            }
            break;
        case GLFW_KEY_LEFT_SHIFT:
            sprint = pressed && g_player.can_sprint;
            logger.debug("Left Shift key %s", pressed ? "pressed" : "released");
            break;
#if ARCHI_DEBUG
        case GLFW_KEY_F1:
            if (pressed) {
                g_player.add_items("LOG", 40);
                g_player.add_items("SLIME_BALL", 40);
                g_player.add_items("GLASS_BOTTLE", 40);
                g_player.add_items("GLASS", 40);
                g_player.add_items("BEEF", 40);
            }
            logger.debug("F1 key %s", pressed ? "pressed" : "released");
            break;
        case GLFW_KEY_F2:
            if (pressed) {
                g_player.num_hotbar_slots = 6;
                for (const auto& [item_type, definition] : item_definitions) {
                    g_player.add_items(item_type, 1);
                }
                // g_player.add_items(GLOWING_DUST, 1);
            }
            logger.debug("F2 key %s", pressed ? "pressed" : "released");
            break;
        case GLFW_KEY_F3:
            if (pressed) {
                RenderSystem::get_instance()->toggle_debug_render();
            }
            break;
        case GLFW_KEY_F6:
            if (pressed) {
                g_player.on_death();
            }
            break;
#endif
        default:
            break;
    }
}

void PlayerControlSystem::on_click(const int button, const int action, int) {
    if (Game::get_instance()->state == Game::State::CUTSCENE) {
        return;
    }
    if (action != GLFW_PRESS) {
        return;
    }

    if (g_player.dead()) {
        return;
    }

    // Disable left click attack when any window is open
    if (RenderSystem::get_instance()->get_ui().check_imgui_wants_mouse()) {
        return;
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT && Game::get_instance()->state == Game::State::PLAYING) {
        handle_attack();
    }
}

void PlayerControlSystem::on_scroll(const double /*xoffset*/, const double yoffset) {
    if (Game::get_instance()->state == Game::State::CUTSCENE) {
        return;
    }

    if (g_player.dead()) {
        return;
    }

    // only allow scrolling when no window in open
    if (!RenderSystem::get_instance()->get_ui().check_imgui_wants_mouse()) {
        // yoffset > 0 means scroll up -> go to previous slot
        // yoffset < 0 means scroll down -> go to next slot
        if (yoffset > 0.0) {
            g_player.active_hotbar_slot =
                (g_player.active_hotbar_slot - 1 + g_player.num_hotbar_slots) % g_player.num_hotbar_slots;
        } else if (yoffset < 0.0) {
            g_player.active_hotbar_slot = (g_player.active_hotbar_slot + 1) % g_player.num_hotbar_slots;
        }

        logger.debug("Active slot changed to %d", g_player.active_hotbar_slot);
    }
}

void PlayerControlSystem::on_mouse_move(const double xpos, const double ypos) {
    mouse_x_pos = static_cast<float>(xpos);
    mouse_y_pos = static_cast<float>(ypos);
}

int PlayerControlSystem::get_active_slot() const {
    return g_player.active_hotbar_slot;
}

bool PlayerControlSystem::is_sprinting() const {
    return sprint;
}

void PlayerControlSystem::sync_player_facing_direction() {
    const auto& last_direction = g_player.last_direction;
    const int vertical = last_direction.y > 0.001f ? FORWARD : (last_direction.y < -0.001f ? BACKWARD : 0);
    const int horizontal = last_direction.x > 0.001f ? RIGHT : (last_direction.x < -0.001f ? LEFT : 0);
    const int walk_state = vertical | horizontal;
    auto& sprite = registry.sprites.get(g_player.entity());
    if (walk_state_to_channel.count(walk_state)) {
        SpriteHandler::set_channel_of_sprite(sprite, walk_state_to_channel.at(walk_state));
    }
}

void PlayerControlSystem::reset_input_state() {
    forward = false;
    left = false;
    backward = false;
    right = false;
    interact = false;
    can_pickup = true;

    if (registry.motions.has(g_player.entity())) {
        registry.motions.get(g_player.entity()).velocity = vec2(0.f);
    }
}
