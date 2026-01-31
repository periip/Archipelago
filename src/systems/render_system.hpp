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
    // Frame buffer
    GLuint fbo;
    // Render buffer
    GLuint rbo;
    // Shaders
    std::unordered_map<std::string, GLuint> shaders;

    ~RenderSystem() override;
    GLFWwindow* create_window();
    void gl_initialize();
    /**
     * @brief Compile shader (copy from A1)
     *
     * @param shader
     */
    void gl_compile_shader(const std::string& key, GLuint type, GLuint shader);
    /**
     * @brief Load and link vertex and fragment shaders (mostly copy from A1)
     *
     * @param key
     * @param vs
     * @param fs
     */
    void gl_load_shader(const std::string& key, const std::string& vs,
                        const std::string& fs);
    void gl_load_all_shaders();
    /**
     * @brief Create geometry buffers for rendering. Implementation referenced
     * from A1 and https://learnopengl.com/Advanced-OpenGL/Framebuffers
     */
    void gl_create_geometry_buffers();
    void gl_has_errors();
    void render();
    void draw();

public:
    /**
     * @brief Initialize the Render System with a config (default loads
     * configs/render.json).
     */
    void initialize(Config a_config = Config(config_path("render.json")));
    void step(float dt) override;
    GLFWwindow* get_window();
};
