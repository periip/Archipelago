#include "systems/render_system.hpp"

#include "core/common.hpp"
#include "core/format.hpp"
#include "systems/world_system.hpp"

// Debugging
namespace {
Logger logger("GLFW");

void glfw_err_cb(int error, const char* desc) {
    logger.error(error + ": " + std::string(desc));
}
}  // namespace

bool RenderSystem::gl_has_errors() {
    GLenum error = glGetError();

    if (error == GL_NO_ERROR) {
        return false;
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

    return true;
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
    auto window = glfwCreateWindow(WINDOW_WIDTH_PX, WINDOW_HEIGHT_PX,
                                   "Archipelago", nullptr, nullptr);
    if (window == nullptr) {
        logger.fatal("Failed to create GLFW window");
        return nullptr;
    }

    // Setting callbacks to member functions (that's why the redirect is needed)
    // Input is handled using GLFW, for more info see
    // http://www.glfw.org/docs/latest/input_guide.html
    // Note for people who are going to touch controls: as per previous
    // discussion we want to handle input in event emitting way, let's see how
    // we can do this later For now I haven't setup the callbacks
    // glfwSetWindowUserPointer(window, this);
    // auto key_redirect = [](GLFWwindow* wnd, int _0, int _1, int _2, int _3) {
    // ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_key(_0, _1, _2, _3); };
    // auto cursor_pos_redirect = [](GLFWwindow* wnd, double _0, double _1) {
    // ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_mouse_move({ _0, _1 });
    // }; auto mouse_button_pressed_redirect = [](GLFWwindow* wnd, int _button,
    // int _action, int _mods) {
    // ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_mouse_button_pressed(_button,
    // _action, _mods); };

    // glfwSetKeyCallback(window, key_redirect);
    // glfwSetCursorPosCallback(window, cursor_pos_redirect);
    // glfwSetMouseButtonCallback(window, mouse_button_pressed_redirect);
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

    logger.info("Creating frame buffer...");
    // Create a frame buffer
    GLuint frame_buffer = 0;
    glGenFramebuffers(1, &frame_buffer);
    glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);
    gl_has_errors();
    // No attachments are configured yet; keep default framebuffer for now.
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    logger.info("Created frame buffer");

    // For some high DPI displays (ex. Retina Display on Macbooks)
    // https://stackoverflow.com/questions/36672935/why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-value
    int frame_buffer_width_px, frame_buffer_height_px;
    glfwGetFramebufferSize(
        window, &frame_buffer_width_px,
        &frame_buffer_height_px);  // Note, this will be 2x the resolution given
                                   // to glfwCreateWindow on retina displays
    if (frame_buffer_width_px != WINDOW_WIDTH_PX) {
        logger.warn(
            "WARNING: retina display! "
            "https://stackoverflow.com/questions/36672935/"
            "why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-"
            "value");

        logger.warn("glfwGetFramebufferSize = " +
                    std::to_string(frame_buffer_width_px) + "," +
                    std::to_string(frame_buffer_height_px));
        logger.warn("requested window width,height = " +
                    std::to_string(WINDOW_WIDTH_PX) + "," +
                    std::to_string(WINDOW_HEIGHT_PX));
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
    // initializeGlTextures();
    // initializeGlEffects();
    // initializeGlGeometryBuffers();
    logger.info("OpenGL initialization complete");
}

RenderSystem::~RenderSystem() {
    glfwDestroyWindow(window);
    glfwTerminate();
}

void RenderSystem::initialize(int a_priority) {
    logger = Logger("RenderSystem");
    gl_initialize();
    GameSystem::initialize(a_priority);

    logger.info("Successfully initialized RenderSystem");
}

void RenderSystem::step(float dt) {
    (void)dt;
    if (!window) {
        return;
    }

    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    glfwSwapBuffers(window);
    gl_has_errors();
}

GLFWwindow* RenderSystem::get_window() {
    return window;
}
