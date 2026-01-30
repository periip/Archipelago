#pragma once

#include "core/common.hpp"
#include "core/config.hpp"
#include "core/logger.hpp"
#include "systems/game_system.hpp"

/**
 * @brief Rendering system to handle all draw requests.
 */
class RenderSystem : public GameSystem<RenderSystem> {
    // In order to allow get instance function in Singleton class to access
    // the instance, we need to be friends with it
    friend class Singleton<RenderSystem>;

    int priority;
    float timer;
    float interval;
    GLFWwindow* window;
    Config config;

    ~RenderSystem() override;
    GLFWwindow* create_window();
    void gl_initialize();
    bool gl_has_errors();

public:
    /**
     * @brief Initialize the Render System with a given priority.
     */
    void initialize(int a_priority);
    void step(float dt) override;
    GLFWwindow* get_window();
};
