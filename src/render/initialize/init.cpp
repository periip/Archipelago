#include "core/common.hpp"
#include "systems/render_system.hpp"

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

    width = config.get<int>("resolution", "width");
    height = config.get<int>("resolution", "height");
    logger.info(format("Initialized window with size (%d, %d)", width, height));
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
    load_all_scenes();
    // gl_create_geometry_buffers();
    logger.info("OpenGL initialization complete");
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
