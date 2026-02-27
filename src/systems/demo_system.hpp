#pragma once

#include <array>

#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "game_system.hpp"

/**
 * System responsible for generating various demos for milestones
 */
class DemoSystem final : public GameSystem<DemoSystem> {
    bool tutorial_complete = false;
    int key_listener_id = -1;
    const Entity w_entity;
    bool w_pressed = false;
    const Entity a_entity;
    bool a_pressed = false;
    const Entity s_entity;
    bool s_pressed = false;
    const Entity d_entity;
    bool d_pressed = false;
    std::vector<Keyframe> tween_keyframes;

    /**
     * @brief Spawns any entities used in this demo.
     */
    void spawn();

    /**
     * @brief Create the tutorial
     */
    void tutorial();

public:
    void initialize(int a_priority) override;
    ~DemoSystem() override;
    void on_key(int key, int, int action, int);
    void step(float dt) override;
    std::string get_system_name() override;
};
