#include "systems/render_system.hpp"

#include <glm/gtc/matrix_transform.hpp>

#include "core/common.hpp"
#include "core/event.hpp"
#include "core/format.hpp"
#include "core/image.hpp"
#include "core/utilities.hpp"
#include "json/common.hpp"
#include "systems/world_system.hpp"

// Debugging

void RenderSystem::gl_has_errors() {
    GLenum error = glGetError();

    if (error == GL_NO_ERROR) {
        return;
    }

    while (error != GL_NO_ERROR) {
        const char* error_str = "";
        switch (error) {
            case GL_INVALID_OPERATION:
                error_str = "INVALID_OPERATION";
                break;
            case GL_INVALID_ENUM:
                error_str = "INVALID_ENUM";
                break;
            case GL_INVALID_VALUE:
                error_str = "INVALID_VALUE";
                break;
            case GL_OUT_OF_MEMORY:
                error_str = "OUT_OF_MEMORY";
                break;
            case GL_INVALID_FRAMEBUFFER_OPERATION:
                error_str = "INVALID_FRAMEBUFFER_OPERATION";
                break;
        }

        logger.fatal(format("OpenGL: %s", error_str));
        error = glGetError();
        assert(false);
    }
}

// Template code from A1
GLFWwindow* RenderSystem::create_window() {
    ///////////////////////////////////////
    // Initialize GLFW
    glfwSetErrorCallback(glfw_err_cb);
    if (!glfwInit()) {
        logger.fatal("Failed to initialize GLFW");
        return nullptr;
    }

    //-------------------------------------------------------------------------
    // If you are on Linux or Windows, you can change these 2 numbers to 4 and 3
    // and enable the glDebugMessageCallback to have OpenGL catch your mistakes
    // for you. GLFW / OGL Initialization
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
#if __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);
    // CK: setting GLFW_SCALE_TO_MONITOR to true will rescale window but then
    // you must handle different scalings glfwWindowHint(GLFW_SCALE_TO_MONITOR,
    // GL_TRUE);		// GLFW 3.3+
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GL_FALSE);  // GLFW 3.3+

    // Create the main window (for rendering, keyboard, and mouse input)
    auto window = glfwCreateWindow(config.get<int>("resolution", "width"),
                                   config.get<int>("resolution", "height"),
                                   "Archipelago", nullptr, nullptr);
    if (window == nullptr) {
        logger.fatal("Failed to create GLFW window");
        return nullptr;
    }

    // Setting callbacks to member functions (that's why the redirect is needed)
    // Input is handled using GLFW, for more info see
    // http://www.glfw.org/docs/latest/input_guide.html
    glfwSetWindowUserPointer(window, this);
    auto key_redirect = [](GLFWwindow* wnd, int key, int scancode, int action,
                           int mods) {
        on_key_pressed.dispatch(key, scancode, action, mods);
    };
    auto cursor_pos_redirect = [](GLFWwindow* wnd, double x, double y) {
        on_mouse_move.dispatch(x, y);
    };
    auto mouse_button_pressed_redirect = [](GLFWwindow* wnd, int button,
                                            int action, int mods) {
        on_mouse_button.dispatch(button, action, mods);
    };

    glfwSetKeyCallback(window, key_redirect);
    glfwSetCursorPosCallback(window, cursor_pos_redirect);
    glfwSetMouseButtonCallback(window, mouse_button_pressed_redirect);
    logger.info("Created OpenGL window");
    return window;
}

// Template code from A1
void RenderSystem::gl_initialize() {
    logger.info("Initializing OpenGL window...");
    window = create_window();
    logger.info("Initialized OpenGL window");

    logger.info("Making OpenGL window context...");
    glfwMakeContextCurrent(window);
    logger.info("Made OpenGL window context");

    logger.info("Initializing glad...");
    const int is_fine = gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
    assert(is_fine != 0);
    logger.info("Initialized glad");

    int width = config.get<int>("resolution", "width");
    int height = config.get<int>("resolution", "height");
    glViewport(0, 0, width, height);

    // For some high DPI displays (ex. Retina Display on Macbooks)
    // https://stackoverflow.com/questions/36672935/why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-value
    int frame_buffer_width_px, frame_buffer_height_px;
    glfwGetFramebufferSize(
        window, &frame_buffer_width_px,
        &frame_buffer_height_px);  // Note, this will be 2x the resolution given
                                   // to glfwCreateWindow on retina displays
    if (frame_buffer_width_px != width) {
        logger.warn(
            "WARNING: retina display! "
            "https://stackoverflow.com/questions/36672935/"
            "why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-"
            "value");

        logger.warn(format("glfwGetFramebufferSize = %d,%d",
                           frame_buffer_width_px, frame_buffer_height_px));
        logger.warn(
            format("requested window width,height = %d,%d", width, height));
    }

    // Hint: Ask your TA for how to setup pretty OpenGL error callbacks.
    // This can not be done in mac os, so do not enable
    // it unless you are on Linux or Windows. You will need to change the window
    // creation code to use OpenGL 4.3 (not suported on mac) and add additional
    // .h and .cpp glDebugMessageCallback((GLDEBUGPROC)errorCallback, nullptr);

    // We are not really using VAO's but without at least one bound we will
    // crash in some systems.
    GLuint vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    gl_has_errors();

    // TODO: Implement (i.e: copy from A1) these functions
    // However, do understand the purpose of these functions
    // initScreenTexture();
    gl_initialize_all_vertices();
    gl_load_all_textures();
    gl_load_all_shaders();
    // gl_create_geometry_buffers();
    logger.info("OpenGL initialization complete");
}

inline void RenderSystem::gl_compile_shader(const std::string& key, GLuint type,
                                            GLuint shader) {
    glCompileShader(shader);
    gl_has_errors();
    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_FALSE) {
        GLint log_len;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_len);
        std::vector<char> log(log_len);
        glGetShaderInfoLog(shader, log_len, &log_len, log.data());
        glDeleteShader(shader);

        gl_has_errors();
        logger.fatal(format("Cannot compile %s.%s.glsl\nLog data:\n%s",
                            key.c_str(), type == GL_VERTEX_SHADER ? "vs" : "fs",
                            log.data()));
        assert(false);
    }
}

inline void RenderSystem::gl_load_shader(const std::string& key,
                                         const std::string& vs,
                                         const std::string& fs) {
    auto vs_c_str = vs.c_str();
    auto fs_c_str = fs.c_str();
    int vs_len = vs.size();
    int fs_len = fs.size();
    GLuint vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vs_c_str, &vs_len);
    GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fs_c_str, &fs_len);
    gl_has_errors();

    // Linking
    GLuint out_program = glCreateProgram();
    glAttachShader(out_program, vertex);
    glAttachShader(out_program, fragment);
    glLinkProgram(out_program);
    gl_has_errors();

    gl_compile_shader(key, GL_VERTEX_SHADER, vertex);
    gl_compile_shader(key, GL_FRAGMENT_SHADER, fragment);

    GLint is_linked = GL_FALSE;
    glGetProgramiv(out_program, GL_LINK_STATUS, &is_linked);
    if (is_linked == GL_FALSE) {
        GLint log_len;
        glGetProgramiv(out_program, GL_INFO_LOG_LENGTH, &log_len);
        std::vector<char> log(log_len);
        glGetProgramInfoLog(out_program, log_len, &log_len, log.data());
        gl_has_errors();

        logger.fatal(
            format("Cannot bind %s.vs.glsl and %s.fs.glsl\nLog data:\n%s)",
                   key.c_str(), key.c_str(), log.data()));
        assert(false);
    }

    glDetachShader(out_program, vertex);
    glDetachShader(out_program, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    gl_has_errors();

    // Index the shader with the key
    shaders[key] = out_program;
}

void RenderSystem::gl_load_all_shaders() {
    auto shader_root_path = shader_path(".");
    std::filesystem::path shader_directory = shader_root_path;
    logger.info(format("Loading shaders from %s", shader_root_path.c_str()));
    std::unordered_map<std::string, std::string> vs_programs;
    std::unordered_map<std::string, std::string> fs_programs;

    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(shader_directory)) {
        if (std::filesystem::is_regular_file(entry)) {
            // Prevent loading any non-glsl files
            if (entry.path().extension() != ".glsl") {
                logger.warn(format(
                    "Non shader file %s appears in shader directory, skipping",
                    entry.path().c_str()));
                continue;
            }

            // Prevent loading any non vertex / fragment shaders
            auto shader_key = entry.path().stem().stem().string();
            auto shader_type = entry.path().stem().extension();
            GLuint gl_shader_type;
            if (!(shader_type == ".vs" || shader_type == ".fs")) {
                logger.warn(format("Unknown shader type for file %s, skipping",
                                   entry.path().c_str()));
                continue;
            }

            // load to appropriate directory
            std::ifstream fs(entry.path());
            std::stringstream ss;
            ss << fs.rdbuf();

            if (shader_type == ".vs") {
                vs_programs[shader_key] = ss.str();
            } else {
                fs_programs[shader_key] = ss.str();
            }

            fs.close();
        }
    }

    for (const auto& [key, program] : vs_programs) {
        if (fs_programs.find(key) == fs_programs.end()) {
            logger.warn(
                format("%s.vs.glsl cannot find corresponding fragment shader, "
                       "skipping",
                       key.c_str()));
            continue;
        }
        // Linkable
        gl_load_shader(key, program, fs_programs[key]);
        logger.debug(
            format("Successfully loaded shaders %s.vs.glsl, %s.fs.glsl",
                   key.c_str(), key.c_str()));
        fs_programs.erase(key);
    }

    for (const auto& [key, _] : fs_programs) {
        logger.warn(
            format("%s.fs.glsl cannot find corresponding vertex shader, "
                   "skipping",
                   key.c_str()));
    }

    logger.info(format("Loaded %d shader(s) from %s", shaders.size(),
                       shader_root_path.c_str()));
}

void RenderSystem::gl_load_all_textures() {
    stbi_set_flip_vertically_on_load(true);
    // For now we assume that all textures are in separate files
    // Later we have to handle spritesheets
    auto texture_root_path = texture_path(".");
    std::filesystem::path texture_directory = texture_root_path;
    logger.info(format("Loading textures from %s", texture_root_path.c_str()));

    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(texture_directory)) {
        if (std::filesystem::is_regular_file(entry)) {
            // Prevent loading any non-png files
            // Let's assume all the assets are in .png format for now
            if (entry.path().extension() != ".png") {
                logger.warn(format(
                    "Non PNG file %s appears in texture directory, skipping",
                    entry.path().c_str()));
                continue;
            }

            // Prevent loading any non vertex / fragment shaders
            auto texture_key = entry.path().filename().string();
            auto image = Image(entry.path().string());

            GLuint texture;
            glGenTextures(1, &texture);
            glBindTexture(GL_TEXTURE_2D, texture);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.get_width(),
                         image.get_height(), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                         image.get_raw_data());
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glGenerateMipmap(GL_TEXTURE_2D);
            gl_has_errors();

            textures[texture_key] = texture;
            logger.debug("Successfully loaded texture " +
                         entry.path().string());
        }
    }

    logger.info(format("Loaded %d texture(s) from %s", textures.size(),
                       texture_root_path.c_str()));
    stbi_set_flip_vertically_on_load(false);
}

template <class T>
void RenderSystem::gl_bind_buffer(GLuint buffer_type,
                                  const std::vector<T>& buffer,
                                  GLuint* buffer_id) {
    glGenBuffers(1, buffer_id);
    glBindBuffer(buffer_type, *buffer_id);
    glBufferData(buffer_type, sizeof(buffer[0]) * buffer.size(), buffer.data(),
                 GL_STATIC_DRAW);
    gl_has_errors();
}

template <class T>
void RenderSystem::gl_initialize_vertices(const std::string& type,
                                          std::vector<T>& vbo,
                                          std::vector<uint16_t>& ibo,
                                          GLuint* vbo_id, GLuint* ibo_id) {
    vbo = config.get<std::vector<T>>("opengl", type, "vbo");
    ibo = config.get<std::vector<uint16_t>>("opengl", type, "ibo");
    gl_bind_buffer(GL_ARRAY_BUFFER, sprite_vbo, vbo_id);
    gl_bind_buffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo, ibo_id);
    gl_has_errors();
    logger.info(format("Successfully binded %s VBO and IBO", type.c_str()));
}

void RenderSystem::gl_initialize_all_vertices() {
    gl_initialize_vertices("sprite", sprite_vbo, sprite_ibo, &sprite_vbo_id,
                           &sprite_ibo_id);
    gl_initialize_vertices("screen", screen_vbo, screen_ibo, &screen_vbo_id,
                           &screen_ibo_id);
}

void RenderSystem::gl_create_geometry_buffers() {
    logger.info("Creating frame buffer...");
    // Create a frame buffer
    glGenFramebuffers(1, &fbo);
    // "By binding to the GL_FRAMEBUFFER target all the next read and write
    // framebuffer operations will affect the currently bound framebuffer."
    // (Quote from OpenGL)
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    gl_has_errors();
    logger.info("Created frame buffer");

    logger.info("Creating render buffer...");
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
                              GL_RENDERBUFFER, rbo);
}

RenderSystem::~RenderSystem() {
    glfwDestroyWindow(window);
    glfwTerminate();
}

void RenderSystem::initialize(Config a_config) {
    logger = Logger("RenderSystem");
    config = std::move(a_config);
    gl_initialize();
    int a_priority = config.get<int>("priority");
    GameSystem::initialize(a_priority);

    logger.info(format("Successfully initialized RenderSystem with priority %d",
                       a_priority));
}

mat4 RenderSystem::to_model_matrix(const Transform& transform) {
    mat4 model = mat4(1.f);
    model = translate(model, transform.position);
    model = rotate(model, radians(transform.rotation.z), vec3(0.f, 0.f, 1.f));
    model = scale(model, vec3(transform.scale, 1.f));
    return model;
};

void RenderSystem::render_sprite(const Texture& texture,
                                 const Transform& transform) {
    // 1. Bind buffer
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 2. Choose shader
    auto program = shaders.at("sprite");
    glUseProgram(program);

    // 3. Enable position and texCoord input
    GLuint position_loc = glGetAttribLocation(program, "inPosition");
    assert(position_loc >= 0);
    glEnableVertexAttribArray(position_loc);
    glVertexAttribPointer(position_loc, 3, GL_FLOAT, GL_FALSE,
                          sizeof(SpriteVertex), (void*)0);
    gl_has_errors();
    GLuint texcoord_loc = glGetAttribLocation(program, "inTexCoord");
    assert(texcoord_loc >= 0);
    glEnableVertexAttribArray(texcoord_loc);
    glVertexAttribPointer(texcoord_loc, 2, GL_FLOAT, GL_FALSE,
                          sizeof(SpriteVertex),
                          (void*)(offsetof(SpriteVertex, tex_coord)));
    gl_has_errors();

    // 4. Bind texture to shader
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture.get_id());
    gl_has_errors();

    // 5. Bind uniforms (specifically modelMatrix) to shader
    mat4 model_matrix = to_model_matrix(transform);
    GLuint model_matrix_loc = glGetUniformLocation(program, "modelMatrix");
    glUniformMatrix4fv(model_matrix_loc, 1, GL_FALSE, (float*)&model_matrix);

    mat4 view_matrix = mat4(1.f);
    GLuint view_matrix_loc = glGetUniformLocation(program, "viewMatrix");
    glUniformMatrix4fv(view_matrix_loc, 1, GL_FALSE, (float*)&view_matrix);

    mat4 projection_matrix = mat4(1.f);
    projection_matrix = ortho(0.f, width, 0.f, height, -1.f, 1.f);
    GLuint projection_matrix_loc =
        glGetUniformLocation(program, "projectionMatrix");
    glUniformMatrix4fv(projection_matrix_loc, 1, GL_FALSE,
                       (float*)&projection_matrix);

    GLuint texture_size_loc =
        glGetUniformLocation(program, "sampleTextureSize");
    glUniform2f(texture_size_loc, texture.get_width(), texture.get_height());

    // 6. Draw
    glDrawElements(GL_TRIANGLES, sprite_ibo.size(), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

void RenderSystem::render() {
    auto layers = scenes.at("test_scene")
                      .get<std::vector<std::vector<SceneObject>>>("layers");
    for (int i = 0; i < layers.size(); i++) {
        // logger.debug(format("Rendering layer %d...", i));
        // glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[i].first);
        glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[i].first);
        glBindRenderbuffer(GL_RENDERBUFFER, render_buffers[i]);
        glClearColor(0.f, 0.f, 0.f, 0.f);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        auto& scene_objects = layers[i];
        for (const auto& scene_object : scene_objects) {
            render_sprite(textures.at(scene_object.sprite),
                          scene_object.transform);
        }
        // logger.debug(format("Rendered layer %d", i));
    }
}

void RenderSystem::draw() {
    auto layers = scenes.at("test_scene")
                      .get<std::vector<std::vector<SceneObject>>>("layers");
    // Bind frame buffer to default screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);
    glClearColor(1.f, 1.f, 1.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
    glActiveTexture(GL_TEXTURE0);
    auto program = shaders.at("screen");
    glUseProgram(program);
    GLint in_position_loc = glGetAttribLocation(program, "inPosition");
    assert(in_position_loc >= 0);
    glEnableVertexAttribArray(in_position_loc);
    glVertexAttribPointer(in_position_loc, 2, GL_FLOAT, GL_FALSE,
                          sizeof(ScreenVertex), (void*)0);

    gl_has_errors();
    for (int i = 0; i < layers.size(); i++) {
        glBindTexture(GL_TEXTURE_2D, frame_buffers[i].second);
        gl_has_errors();
        glDrawElements(GL_TRIANGLES, screen_ibo.size(), GL_UNSIGNED_SHORT,
                       nullptr);
        gl_has_errors();
    }
}

void RenderSystem::step(float dt) {
    render();
    draw();
    glfwSwapBuffers(window);
}

GLFWwindow* RenderSystem::get_window() {
    return window;
}
