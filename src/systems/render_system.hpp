#pragma once
#include <deque>
#include <unordered_map>
#include <utility>

#include "core/config.hpp"
#include "core/ecs/components.hpp"
#include "core/glad.hpp"
#include "core/map.hpp"
#include "freetype/freetype.h"
#include "freetype/fttypes.h"
#include "GLFW/glfw3.h"
#include "render/font.hpp"
#include "render/ui/pause_screen.hpp"
#include "render/ui/user_interface.hpp"
#include "render/vertices.hpp"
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
    int window_width = 0;  // logical window size (for mac mouse coords)
    int window_height = 0;
    int pending_width;
    int pending_height;
    float aspect_ratio;
    float culling_radius = 0.f;
    int max_layers;
    bool resize_pending;
    vec2 default_size;
    GLFWcursor* cursor = nullptr;

    // Depth test layers storing which layers perform depth test
    std::vector<int> depth_test_layers;
    std::vector<int> flat_view_layers;
    std::vector<int> light_layers;
    std::vector<int> flashlight_layers;
    std::vector<int> distance_check_layers;

    // Fog of war transition
    float current_fog_radius = 0.0f;

    // Geometry buffers
    std::vector<std::pair<GLuint, GLuint>> frame_buffers;  // FBO, texture
    std::vector<GLuint> render_buffers;                    // RBO, depth

    // Vertex Array Object
    GLuint vao;
    GLuint instance_vao;  // VAO for instanced sprite rendering
    GLuint map_instance_vao;
    GLuint instance_vbo_id = 0;
    size_t instance_vbo_capacity_bytes = 0;
    bool instance_sprite_attributes_initialized = false;

    // Sprite VBO and IBO
    std::vector<TileVertex> tile_vbo;  // Vertex data
    std::vector<uint16_t> tile_ibo;    // Index data
    GLuint tile_vbo_id;                // GPU buffer ID
    GLuint tile_ibo_id;

    // Text VAO and VBO for rendering text
    GLuint text_vao;
    GLuint text_vbo_id;
    FT_Library ft;

    // Shaders, textures, fonts, uniform locations: String-keyed maps for easy lookup
    std::unordered_map<std::string, GLuint> shaders;
    std::unordered_map<std::string, Texture> textures;
    std::unordered_map<std::string, std::vector<Character>> fonts;
    std::unordered_map<std::string, GLint> loc_cache;
    std::unordered_map<std::string, std::pair<GLuint, GLuint>> mesh_to_vao_vbo;  // VAO, VBO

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

    // Flat matrix for UI
    const mat3 flat_view_matrix = mat3(1.f);
    mat4 flat_projection_matrix;

    // Scenes
    std::unordered_map<std::string, Config> scenes;

    // Key event listener
    int key_listener_id;
    int resize_listener_id;

    // FPS variables
    double time_passed;
    int fps;                // avg fps
    float frame_time;       // avg frame time
    float one_percent_low;  // avg of slowest 1% of fps
    std::deque<float> frame_times;

    bool debug_collision = false;
    bool skip_gl_errors = false;  // Skip GL error checks for batch operations
    void render_transform_positions();

    // Debug render
    bool debug_render;
    float death_vignette_fade_duration_ms = 4000.f;
    float death_vignette_max_alpha = 0.85f;
    float death_vignette_radius = 0.5f;
    float death_vignette_softness = 0.45f;

    // Screens
    PauseScreen pause_screen;

    RenderSystem();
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
    void load_all_fonts();
    bool load_font(const std::string& path, const std::string& font_key);
    void freetype_initialize();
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
    void gl_destroy_layer_buffers();
    void recompute_culling_radius();
    void apply_pending_resize();
    bool distance_check(const mat3& model_matrix);
    /**
     * @brief Render text to screen. Implementation sort-of referenced from
     * https://learnopengl.com/In-Practice/Text-Rendering
     *
     * @param text
     * @param model_matrix
     * @param view_matrix
     * @param projection_matrix
     * @param color
     */
    void render_text(const Text& text, const mat3& model_matrix, const mat3& view_matrix, const mat4& projection_matrix,
                     const vec4& color);

    /**
     * @brief Render a sprite to screen
     *
     * @param sprite
     * @param model_matrix
     * @param view_matrix
     * @param projection_matrix
     * @param color
     * @param shape_only If true, only the silhouette will be rendered with color `color`
     */
    void render_sprite(const Sprite& sprite, const mat3& model_matrix, const mat3& view_matrix,
                       const mat4& projection_matrix, const float bottom_y, const vec4& color = vec4(1.f),
                       const bool shape_only = false);

    /**
     * @brief Render matching sprite instances to screen
     *
     * @param sprite
     * @param model_matrix
     * @param view_matrix
     * @param projection_matrix
     * @param color
     * @param shape_only If true, only the silhouette will be rendered with color `color`
     */
    void render_sprites_instanced(const std::vector<InstanceData>& instances, GLuint texture_id,
                                  const mat3& view_matrix, const mat4& projection_matrix,
                                  const bool shape_only = false);
    /**
     * @brief Render outline of a sprite
     *
     * @param sprite
     * @param model_matrix
     * @param view_matrix
     * @param projection_matrix
     * @param outline
     */
    void render_outline(const Sprite& sprite, const mat3& model_matrix, const mat3& view_matrix,
                        const mat4& projection_matrix, const Outline& outline);
    /**
     * @brief Render debug meshes for entities with DebugMesh component
     */
    void render_debug_mesh(const TriangleMesh& mesh, const mat3& model_matrix, const mat3& view_matrix,
                           const mat4& projection_matrix, const vec4& color = vec4(1.f, 0.f, 0.f, 1.f));
    void render_debug_mesh(const AABB& box, const mat3& model_matrix, const mat3& view_matrix,
                           const mat4& projection_matrix, const vec4& color = vec4(1.f, 0.f, 0.f, 1.f));
    /**
     * @brief Render all textures to their corresponding layers (frame buffers)
     *
     */
    void render();
    /**
     * @brief Apply light post-processing effect to the layers.
     *
     */
    void post_processing_light(float dt);
    /**
     * @brief Add outlines to sprites and render to outline layer.
     *
     */
    void post_processing_outline();
    /**
     * @brief Handles all the post-processing logic
     *
     */
    void post_processing(float dt);
    /**
     * @brief Draw all the layers in their corresponding orders
     *
     */
    void draw();
    void draw_death_vignette_overlay();

    /**
     * @brief Calculates FPS at a constant rate
     */
    void calculate_performance_metrics(float dt);

    vec2 get_texture_normalized_world_size(const ivec2& image_size) const;

    float get_bottom_y(Entity entity, const mat3& model_matrix) const;

    /**
     * @brief Check if OpenGL returns some errors after OpenGL operations.
     *
     */
    void gl_has_errors();
    const char* get_ft_error(FT_Error error);

public:
    bool toggle_fps;

    /**
     * @brief Initialize the Render System with a config (default loads
     * configs/render.json).
     */
    void initialize(int a_priority) override;

    /**
     * @brief Initialize ImGUI
     *
     */
    void ui_initialize();

    /**
     * @brief Render all entities with both Texture and Motion
     * components attached for each step.
     *
     * @param dt
     */
    void step(float dt) override;

    GLFWwindow* get_window();
    float get_aspect_ratio() const;
    float get_culling_radius() const;
    float get_death_vignette_progress() const;
    bool is_death_prompt_visible() const;

    /**
     * @brief Return a texture based on the name (key)
     *
     * @param sprite_name
     * @param suppress_warning If true, it suppresses warning logs when texture is not found
     * @return Texture&
     */
    Texture& query_texture(const std::string& sprite_name, bool suppress_warning = false);

    /**
     * @brief Return a shader based on the name (key)
     *
     * @param shader_name
     * @return GLuint
     */
    GLuint query_shader(const std::string& shader_name);

    /**
     * @brief Attach texture according based on extracted TileInstance from map.json
     *
     * @param map
     * @return GLuint The returned textured map ID
     */
    GLuint pre_render_map(int map_width, int map_height, std::vector<TileInstance>& instances);

    /**
     * Handle render events through keystrokes.
     * @listen on_key_pressed
     * @param key The key being pressed.
     * @param action The action of the key being pressed.
     */
    void on_key(const int key, int, const int action, int);

    /**
     * Handle framebuffer resize events from GLFW.
     */
    void on_framebuffer_resize(int new_width, int new_height);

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
     * @brief Get location of an attribute in the shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform attribute name
     * @param strict If true, it ensures the attribute is passed to shader
     * @return GLint The attribute location
     */
    GLint get_attrib_loc(GLuint program, const std::string& name, bool strict = false);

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
     * @brief Bind mat4x3 uniform to shader
     *
     * @param program The shader program OpenGL ID
     * @param name The uniform variable name
     * @param mat The mat4x3 to bind
     * @param strict If true, it ensures the uniform is passed to shader
     */
    void bind_uniform(GLuint program, const std::string& name, const mat4x3& mat, bool strict = false);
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
                       size_t offset, bool is_instanced = false, bool strict = false);
    /**
     * @brief Bind mat3 function
     *
     * @param program The shader program OpenGL ID
     * @param name The name of the input variable

     * @param stride How much should it skip to go to the next vertex
     * @param offset The starting offset
     * @param strict If true, it ensures the mat3 is passed to shader
     */
    void bind_instance_mat3(GLuint program, const std::string& name, int stride, size_t offset, bool strict = false);
    void bind_instance_mat4(GLuint program, const std::string& name, int stride, size_t offset, bool strict = false);
    void bind_instance_mat4x3(GLuint program, const std::string& name, int stride, size_t offset, bool strict = false);

    /**
     * @param data Buffer data
     * @param width Bitmap width
     * @param height Bitmap height
     * @param format OpenGL format for storing texture
     */
    GLuint create_texture_from_data(const unsigned char* data, int width, int height, GLenum format);

    std::string get_system_name() override;
    vec2 get_world_size(vec2 curr_size, float image_aspect_ratio);

    /**
     * @brief Returns window width
     */
    int get_window_width();

    /**
     * @brief Returns window height
     */
    int get_window_height();

    int get_logical_width();
    int get_logical_height();

    vec2 get_default_size();
    void toggle_debug_render();

    /**
     * @brief Toggle GL error checking. Saves a lot of time during batch operations in pre_render_map.
     * @param enabled If true, skip gl_has_errors() calls
     */
    void set_skip_gl_errors(bool enabled) {
        skip_gl_errors = enabled;
    }

    void render_performance_metrics();
    vec2 normalized_to_screen_position(const vec2& normalized_position) const;

    void draw_fullscreen_texture(const std::string& texture_name);
    void draw_text_screen_space(const std::string& text, const std::string& font_name, float x, float y, float scale,
                                vec4 color);

    void draw_rect_screen_space(float cx, float cy, float w, float h, vec4 color);
    vec2 measure_text(const std::string& text, const std::string& font_name, float scale);

    bool load_image(const std::string& image_path, GLFWimage& image, std::vector<stbi_uc>& pixels);

    UserInterface& get_ui() {
        return ui;
    }
};
