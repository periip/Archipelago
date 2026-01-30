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

    float timer;
    float interval;
    Config config;

    // OpenGL variables
    GLFWwindow* window;
    GLuint frame_buffer;

    ~RenderSystem() override;
    GLFWwindow* create_window();
    void gl_initialize();
    bool gl_has_errors();

public:
    /**
     * @brief Initialize the Render System with a config (default loads
     * configs/render.json).
     */
    void initialize(Config a_config = Config(config_path("render.json")));
    void step(float dt) override;
    GLFWwindow* get_window();
};
