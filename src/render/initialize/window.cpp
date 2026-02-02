#include "core/common.hpp"
#include "systems/render_system.hpp"

// Template code from A1
namespace {
Logger logger("GLFW");

void glfw_err_cb(int error, const char* desc) {
    logger.error(error + ": " + std::string(desc));
}
}  // namespace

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

    // glfwSetKeyCallback(window, key_redirect);
    // glfwSetCursorPosCallback(window, cursor_pos_redirect);
    // glfwSetMouseButtonCallback(window, mouse_button_pressed_redirect);
    logger.info("Created OpenGL window");
    return window;
}
