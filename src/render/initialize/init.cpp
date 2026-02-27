#include <algorithm>
#include <numeric>
#include <string>

#include "core/common.hpp"
#include "core/glad.hpp"
#include "render/layers.hpp"
#include "systems/render_system.hpp"

// Debugging
void RenderSystem::gl_has_errors() {
#ifdef ARCHI_DEBUG
    GLenum error = glGetError();

    if (error == GL_NO_ERROR) {
        return;
    }

    while (error != GL_NO_ERROR) {
        const char* error_str;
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
            default:
                error_str = "UNKNOWN_ERROR";
                break;
        }

        logger.fatal("OpenGL: %s", error_str);
        error = glGetError();
    }
    assert(false);
#endif
}

// Template code from A1
void RenderSystem::gl_initialize() {
    logger.info("Initializing OpenGL window...");
    create_window();
    logger.info("Initialized OpenGL window");

    logger.info("Making OpenGL window context...");
    glfwMakeContextCurrent(window);  // all OpenGL calls apply to this window
    glfwSwapInterval(0);             // Disable vsync (must be called after context is current)
    logger.info("Made OpenGL window context");

    logger.info("Initializing glad...");
    [[maybe_unused]] const int is_fine = gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress));
    assert(is_fine != 0);
    logger.info("Initialized glad");  // GLAD: Loads OpenGL function pointers

    width = config.get<int>("resolution", "width");
    height = config.get<int>("resolution", "height");
    aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
    flat_projection_matrix = ortho(0.f, static_cast<float>(width), 0.f, static_cast<float>(height), -10000.f, 10000.f);

    max_layers = static_cast<int>(LayerType::LAYER_TYPE_COUNT);
    const auto& depth_test_layer_names = config.get<std::vector<std::string>>("depthTestLayers");
    const auto& flat_view_layer_names = config.get<std::vector<std::string>>("flatViewLayers");
    const auto& daynight_layer_names = config.get<std::vector<std::string>>("daynightLayers");
    std::transform(depth_test_layer_names.begin(), depth_test_layer_names.end(), std::back_inserter(depth_test_layers),
                   [](const std::string& name) { return static_cast<int>(string_to_layer_type(name)); });
    std::transform(flat_view_layer_names.begin(), flat_view_layer_names.end(), std::back_inserter(flat_view_layers),
                   [](const std::string& name) { return static_cast<int>(string_to_layer_type(name)); });
    std::transform(daynight_layer_names.begin(), daynight_layer_names.end(), std::back_inserter(daynight_layers),
                   [](const std::string& name) { return static_cast<int>(string_to_layer_type(name)); });

    auto default_size_x = config.get_optional<float>("defaultSize", "x");
    auto default_size_y = config.get_optional<float>("defaultSize", "y");
    if (!default_size_x.has_value() && !default_size_y.has_value()) {
        logger.fatal("No default size provided for textures, quitting");
        assert(false);
    }
    default_size = vec2(default_size_x.value_or(-1.f), default_size_y.value_or(-1.f));

    glViewport(0, 0, width, height);  // rendering area
    logger.info("Initialized window with size (%d, %d)", width, height);

    // For some high DPI displays (ex. Retina Display on Macbooks)
    // https://stackoverflow.com/questions/36672935/why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-value
    int frame_buffer_width_px, frame_buffer_height_px;
    glfwGetFramebufferSize(window, &frame_buffer_width_px,
                           &frame_buffer_height_px);  // Note, this will be 2x the resolution given
                                                      // to glfwCreateWindow on retina displays
    if (frame_buffer_width_px != width) {
        logger.warn(
            "WARNING: retina display! "
            "https://stackoverflow.com/questions/36672935/"
            "why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-"
            "value");

        logger.warn("glfwGetFramebufferSize = %d,%d", frame_buffer_width_px, frame_buffer_height_px);
        logger.warn("requested window width,height = %d,%d", width, height);
    }

    // Hint: Ask your TA for how to setup pretty OpenGL error callbacks.
    // This can not be done in mac os, so do not enable
    // it unless you are on Linux or Windows. You will need to change the window
    // creation code to use OpenGL 4.3 (not suported on mac) and add additional
    // .h and .cpp glDebugMessageCallback((GLDEBUGPROC)errorCallback, nullptr);

    // We are not really using VAO's but without at least one bound we will
    // crash in some systems.
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    gl_has_errors();

    // TODO(alex): Implement (i.e: copy from A1) these functions
    // However, do understand the purpose of these functions
    // initScreenTexture();
    gl_initialize_all_vertices();
    gl_load_all_textures();
    gl_load_all_shaders();
    gl_create_layer_buffers();
    load_all_scenes();
    logger.info("OpenGL initialization complete");
}

void RenderSystem::gl_create_layer_buffers() {
    // Stencil buffer initialization
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    logger.info("Creating layer buffers...");
    // Create geometry buffers
    // Create additional one layer for post processing
    for (int i = 0; i < max_layers + 1; i++) {
        // Frame
        // Creates separate framebuffers for each layer
        logger.debug("Creating frame buffer %d...", i);
        GLuint fbo;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER,
                          fbo);  // Render target (render to texture instead of screen)
        gl_has_errors();

        GLuint fbo_texture;
        glGenTextures(1, &fbo_texture);
        glBindTexture(GL_TEXTURE_2D, fbo_texture);
        // Creates a texture to store the layer's
        // rendered output (Same size as window)
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, fbo_texture,
                             0);  // Attaches the texture to the framebuffer as the color output
        gl_has_errors();

        frame_buffers.emplace_back(fbo, fbo_texture);  // Stores the framebuffer and its texture
        logger.debug("Created frame buffer %d", i);

        logger.debug("Creating render buffer %d...", i);
        // Render
        GLuint rbo;  // Renderbuffer Object: Stores depth information, enables
                     // depth testing
        glGenRenderbuffers(1, &rbo);
        gl_has_errors();

        glBindRenderbuffer(GL_RENDERBUFFER, rbo);

        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbo);
        gl_has_errors();
        assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
        render_buffers.emplace_back(rbo);  // Each layer renders to its own texture, then they're
                                           // composited together
        logger.debug("Created render buffer %d", i);
    }
    gl_has_errors();
    logger.info("Created %d layer buffers", max_layers + 1);
}
