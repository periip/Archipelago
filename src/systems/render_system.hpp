#pragma once

#include "core/common.hpp"
#include "core/logger.hpp"
#include "systems/game_system.hpp"

/**
 * @brief Rendering system to handle all draw requests.
 */
class RenderSystem : public GameSystem, public Singleton<RenderSystem> {
    friend class Singleton<RenderSystem>;

    int priority;
    float timer;
    float interval;
    GLFWwindow* window;

    ~RenderSystem() override;
    GLFWwindow* create_window();
    void gl_initialize();

public:
    void initialize(int a_priority);
    void step(float dt) override;
    GLFWwindow* get_window();
};