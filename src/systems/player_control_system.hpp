#pragma once

#include <array>

#include "core/game.hpp"
#include "game_system.hpp"
#include "glm/vec2.hpp"

/**
 * System responsible for handling inputs that control the player.
 */
class PlayerControlSystem final : public GameSystem<PlayerControlSystem> {
    friend class Singleton<PlayerControlSystem>;

    static constexpr float MOTION_STEP_AMOUNT = 80.f;
    static constexpr int NUM_SLOTS = 3;

    static constexpr float FOOTSTEP_PERIOD_MS = 333.f;
    int key_listener_id = -1;
    int mouse_button_listener_id = -1;
    int scroll_listener_id = -1;
    int mouse_move_listener_id = -1;
    bool forward = false;
    bool left = false;
    bool backward = false;
    bool right = false;
    bool interact = false;
    bool can_pickup = true;
    float mouse_x_pos;
    float mouse_y_pos;

    const int FORWARD = 8, BACKWARD = 4, LEFT = 2, RIGHT = 1;
    const std::unordered_map<int, int> walk_state_to_channel{
        {FORWARD, 0},  {FORWARD | RIGHT, 1}, {RIGHT, 2}, {BACKWARD | RIGHT, 3},
        {BACKWARD, 4}, {BACKWARD | LEFT, 5}, {LEFT, 6},  {FORWARD | LEFT, 7}};

    ~PlayerControlSystem() override;

public:
    void initialize(int a_priority) override;

    void step(float dt) override;

    std::string get_system_name() override;

    /**
     * Handle the WASD movement of the player based on the key(s) being pressed.
     * @listen on_key_pressed
     * @param key The key being pressed.
     * @param action The action of the key being pressed.
     */
    void on_key(int key, int, int action, int);

    /**
     * Handle the players primary attack on left click.
     * @listen on_mouse_button
     * @param button The key being pressed.
     * @param action The action of the key being pressed.
     */
    void on_click(int button, int action, int);

    /**
     * Handle mouse scroll to cycle the active hotbar slot.
     * @listen on_scroll
     * @param xoffset Horizontal scroll (unused).
     * @param yoffset Vertical scroll: positive = scroll up, negative = scroll down.
     */
    void on_scroll(double xoffset, double yoffset);

    /**
     * Handle mouse movement to rotate the player.
     * @listen on_mouse_move
     * @param xpos The new x position of the mouse.
     * @param ypos The new y position of the mouse.
     */
    void on_mouse_move(double xpos, double ypos);

    // Returns the currently active hotbar slot index (0-2 for now), or -1 if none.
    int get_active_slot() const;

    /**
     * @brief Syncs the player's character facing direction with their respective last direction.
     *
     */
    void sync_player_facing_direction();

private:
    void handle_movement();
    void handle_attack();
    void handle_interact();
    void reset_input_state();

    glm::vec2 screen_to_world(float screen_x, float screen_y) const;
};
