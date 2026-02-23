#pragma once
#include <deque>
#include <utility>

#include "core/common.hpp"
#include "core/config.hpp"
#include "core/ecs/components.hpp"
#include "render/common.hpp"
#include "render/font_renderer.hpp"
#include "render/ui/user_interface.hpp"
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

    // OpenGL window
    GLFWwindow* window;
    int width;
    int height;
    float aspect_ratio;
    int max_layers;

    // Geometry buffers
    std::vector<std::pair<GLuint, GLuint>> frame_buffers;  // FBO, texture
    std::vector<GLuint> render_buffers;                    // RBO, depth

    // Vertex Array Object
    GLuint vao;

    // Shaders: String-keyed maps for easy lookup
    std::unordered_map<std::string, GLuint> shaders;
    std::unordered_map<std::string, Texture> textures;

    // Sprite VBO and IBO
    std::vector<SpriteVertex> sprite_vbo;  // Vertex data
    std::vector<uint16_t> sprite_ibo;      // Index data
    GLuint sprite_vbo_id;                  // GPU buffer ID
    GLuint sprite_ibo_id;

    // Screen VBO and IBO
    std::vector<ScreenVertex> screen_vbo;
    std::vector<uint16_t> screen_ibo;
    GLuint screen_vbo_id;
    GLuint screen_ibo_id;

    // User Interface
    UserInterface ui;

    // Scenes
    std::unordered_map<std::string, Config> scenes;

    // Font Renderer
    FontRenderer font_renderer;

    // Key event listener
    int key_listener_id;

    // FPS variables
    bool toggle_fps;
    double time_passed;
    int fps;                // avg fps
    float frame_time;       // avg frame time
    float one_percent_low;  // avg of slowest 1% of fps
    std::deque<float> frame_times;

    ~RenderSystem() override;
    /**
     * @brief Create a window (copy from A1)
     */
    void create_window();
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
    void gl_load_shader(const std::string& key, const std::string& vs, const std::string& fs);
    /**
     * @brief Loads all shaders to OpenGL.
     *
     */
    void gl_load_all_shaders();
    /**
     * @brief Loads all textures to OpenGL.
     *
     */
    void gl_load_all_textures();
    /**
     * @brief Helper function for gl_initialize_all_vertices
     *
     * @tparam T
     * @param type
     * @param vbo
     * @param ibo
     * @param vbo_id
     * @param ibo_id
     */
    template <class T>
    void gl_initialize_vertices(const std::string& type, std::vector<T>& vbo, std::vector<uint16_t>& ibo,
                                GLuint* vbo_id, GLuint* ibo_id);
    /**
     * @brief Initialize the quads and triangles for rendering sprites and
     * screens.
     *
     */
    void gl_initialize_all_vertices();
    /**
     * @brief Load all scenes from config/scenes folder.
     *
     */
    void load_all_scenes();
    /**
     * @brief Bind buffers to OpenGL. Implementation referenced from A1.
     *
     * @tparam T
     * @param buffer
     * @param buffer_id
     */
    template <class T>
    void gl_bind_buffer(GLuint buffer_type, const std::vector<T>& buffer, GLuint* buffer_id);
    /**
     * @brief Create frame and render buffers for rendering. Implementation
     * sort-of referenced from A1 and
     * https://learnopengl.com/Advanced-OpenGL/Framebuffers
     */
    void gl_create_layer_buffers();

    /**
     * @brief Convert a Transform struct to model matrix
     *
     * @param transform
     * @return mat4
     */
    mat4 to_model_matrix(const Transform& transform);

    /**
     * @brief Render a texture to the screen based on the transform component
     * given
     *
     * @param texture
     * @param transform
     * @param view_matrix
     * @param projection_matrix
     */
    void render_sprite(const Texture& texture, const Transform& transform, const mat4& view_matrix,
                       const mat4& projection_matrix, const Keyframe& keyframe = Keyframe());
    /**
     * @brief Render all textures to their corresponding layers (frame buffers)
     *
     */
    void render();
    /**
     * @brief Handles all the post-processing logic
     *
     */
    void post_processing();
    /**
     * @brief Draw all the layers in their corresponding orders
     *
     */
    void draw();

    /**
     * @brief Calculates FPS at a constant rate
     */
    void calculate_performance_metrics(float dt);

    /**
     * @brief Displays FPS in top right of screen
     */
    void render_performance_metrics();

public:
    using GameSystem<RenderSystem>::initialize;

    /**
     * @brief Initialize the Render System with a config (default loads
     * configs/render.json).
     */
    void initialize(Config a_config = Config(config_path("render.json")));
    /**
     * @brief Render all entities with both Texture and Motion
     * components attached for each step.
     *
     * @param dt
     */
    void step(float dt) override;
    GLFWwindow* get_window();
    /**
     * @brief Return a texture based on the name (key)
     *
     * @param sprite_name
     * @return Texture&
     */
    Texture& query_texture(const std::string& sprite_name);

    /**
     * @brief Return a shader based on the name (key)
     *
     * @param shader_name
     * @return GLuint
     */
    GLuint query_shader(const std::string& shader_name);

    /**
     * @brief Attach texture according to the pixel color of the map
     *
     * @param map
     * @return GLuint The returned textured map ID
     */
    GLuint pre_render_map(const Texture& map);

    /**
     * @brief Check if OpenGL returns some errors after OpenGL operations.
     *
     */
    void gl_has_errors();

    /**
     * Handle render events through keystrokes.
     * @listen on_key_pressed
     * @param key The key being pressed.
     * @param action The action of the key being pressed.
     */
    void on_key(const int key, int, const int action, int);

    /**
     * @brief Returns window width
     */
    int get_window_width();

    /**
     * @brief Returns window width
     */
    int get_window_height();

    /**
     * @brief Get location of a uniform in the shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param strict If true, it ensures the uniform is passed to shader
     * @return GLint The uniform location
     */
    GLint get_uniform_loc(GLuint program, const std::string& name, bool strict = false);
    /**
     * @brief Bind mat3 uniform to shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param mat The mat3 to bind
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_uniform(GLuint program, const std::string& name, const mat3& mat, bool strict = false);
    /**
     * @brief Bind mat4 uniform to shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param mat The mat4 to bind
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_uniform(GLuint program, const std::string& name, const mat4& mat, bool strict = false);
    /**
     * @brief Bind float to shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param f The float to bind
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_uniform(GLuint program, const std::string& name, float f, bool strict = false);
    /**
     * @brief Bind vec2 to shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param vec The vec2 to bind
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_uniform(GLuint program, const std::string& name, const vec2& vec, bool strict = false);
    /**
     * @brief Bind vec3 to shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param vec The vec3 to bind
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_uniform(GLuint program, const std::string& name, const vec3& vec, bool strict = false);
    /**
     * @brief Bind vec4 to shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param vec The vec4 to bind
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_uniform(GLuint program, const std::string& name, const vec4& vec, bool strict = false);
    /**
     * @brief Bind int to shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param i The int to bind
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_uniform(GLuint program, const std::string& name, int i, bool strict = false);
    /**
     * @brief Bind ivec2 to shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param ivec The ivec2 to bind
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_uniform(GLuint program, const std::string& name, const ivec2& ivec, bool strict = false);
    /**
     * @brief Bind ivec3 to shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param ivec The ivec3 to bind
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_uniform(GLuint program, const std::string& name, const ivec3& ivec, bool strict = false);
    /**
     * @brief Bind ivec4 to shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param ivec The ivec4 to bind
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_uniform(GLuint program, const std::string& name, const ivec4& ivec, bool strict = false);
    /**
     * @brief Bind texture utility function
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param tid The texture OpenGL ID
     * @param loc The texture location number
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_texture(GLuint program, const std::string& name, GLuint tid, int loc, bool strict = false);
    /**
     * @brief Bind vertices utility function
     *
     * @param program The shader program OpenGL ID
     * @param name The name of the input variable
     * @param size The size of the input variable (1 to 4 corresponds to float, vec2, vec3, vec4)
     * @param type The type of input (usually GL_FLOAT)
     * @param normalized Whether to normalize the input (usually GL_FALSE)
     * @param stride How much should it skip to go to the next vertex
     * @param offset The starting offset
     * @param strict If true, it ensures the vertices are passed to shader
     */
    void bind_vertices(GLuint program, const std::string& name, int size, int type, int normalized, int stride,
                       size_t offset, bool strict = false);

    /**
     * @brief Render a texture to the screen based on the transform component
     * given
     *
     * @param texture
     * @param transform
     * @param view_matrix
     * @param projection_matrix
     */
    void render_sprite(const Texture& texture, const Transform& transform, const mat4& view_matrix,
                       const mat4& projection_matrix, const Keyframe& keyframe = Keyframe());
    /**
     * @brief Render all textures to their corresponding layers (frame buffers)
     *
     */
    void render();
    /**
     * @brief Handles all the post-processing logic
     *
     */
    void post_processing();
    /**
     * @brief Draw all the layers in their corresponding orders
     *
     */
    void draw();

public:
    using GameSystem<RenderSystem>::initialize;

    /**
     * @brief Initialize the Render System with a config (default loads
     * configs/render.json).
     */
    void initialize(Config a_config = Config(config_path("render.json")));
    /**
     * @brief Render all entities with both Texture and Motion
     * components attached for each step.
     *
     * @param dt
     */
    void step(float dt) override;

    std::string get_system_name() override;

    GLFWwindow* get_window();
    /**
     * @brief Return a texture based on the name (key)
     *
     * @param sprite_name
     * @return Texture&
     */
    Texture& query_texture(const std::string& sprite_name);
    /**
     * @brief Attach texture according to the pixel color of the map
     *
     * @param map
     * @return GLuint The returned textured map ID
     */
    GLuint pre_render_map(const Texture& map);

    /**
     * @brief Creates a texture from font buffer data
     *
     * @param data Buffer data
     * @param width Bitmap width
     * @param height Bitmap height
     * @param format OpenGL format for storing texture
     */
    GLuint create_texture_from_data(const unsigned char* data, int width, int height, GLenum format);
};
