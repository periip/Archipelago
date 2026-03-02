#pragma once

#include <array>

#include "game_system.hpp"
#include "glm/vec2.hpp"

/**
 * System responsible for handling inputs that control the player.
 */
class PlayerControlSystem final : public GameSystem<PlayerControlSystem> {
    friend class Singleton<PlayerControlSystem>;

    static constexpr float MOTION_STEP_AMOUNT = 200.f;
    static constexpr int NUM_SLOTS = 3;

    static constexpr float FOOTSTEP_PERIOD_MS = 333.f;
    int key_listener_id = -1;
    int mouse_button_listener_id = -1;
    int scroll_listener_id = -1;
    bool forward = false;
    bool left = false;
    bool backward = false;
    bool right = false;
    bool interact = false;
    bool can_pickup = true;
    // Active hotbar slot index (0-2).
    int active_slot = 0;
    float footstep_timer_ms = FOOTSTEP_PERIOD_MS;
    bool last_footstep_right = false;
    glm::vec2 last_direction{0.f, 1.f};
    float attack_cooldown_ms = 0.f;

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

    // Returns the currently active hotbar slot index (0-2 for now), or -1 if none.
    int get_active_slot() const;

private:
    void handle_movement(float dt);
    void handle_attack();
    void handle_interact();
    void handle_footstep(float dt);
};
