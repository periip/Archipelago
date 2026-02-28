#include "core/common.hpp"
#include "core/event.hpp"
#include "systems/render_system.hpp"

// Template code from A1
namespace {
Logger logger("GLFW", LoggerCategory::Render);

void glfw_err_cb(int error, const char* desc) {
    logger.error("%d: %s", error, desc);
}
}  // namespace

// Template code from A1
// The template is kinda bruh
void RenderSystem::create_window() {
    ///////////////////////////////////////
    // Initialize GLFW
    glfwSetErrorCallback(glfw_err_cb);
    if (!glfwInit()) {
        logger.fatal("Failed to initialize GLFW");
        return;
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

    // Create the main window with title "Archipelago" (for rendering, keyboard, and mouse input)
    window = glfwCreateWindow(config.get<int>("resolution", "width"), config.get<int>("resolution", "height"),
                              "Archipelago", nullptr, nullptr);
    if (window == nullptr) {
        logger.fatal("Failed to create GLFW window");
        return;
    }

    // Setting callbacks to member functions (that's why the redirect is needed)
    // Input is handled using GLFW, for more info see
    // http://www.glfw.org/docs/latest/input_guide.html
    glfwSetWindowUserPointer(window, this);
    auto key_redirect = [](GLFWwindow* /*wnd*/, int key, int scancode, int action, int mods) {
        on_key_pressed.dispatch(key, scancode, action, mods);
    };
    auto cursor_pos_redirect = [](GLFWwindow* /*wnd*/, double x, double y) { on_mouse_move.dispatch(x, y); };
    auto mouse_button_pressed_redirect = [](GLFWwindow* /*wnd*/, int button, int action, int mods) {
        on_mouse_button.dispatch(button, action, mods);
    };
    auto scroll_redirect = [](GLFWwindow* /*wnd*/, double xoffset, double yoffset) {
        on_scroll.dispatch(xoffset, yoffset);
    };

    glfwSetKeyCallback(window, key_redirect);
    glfwSetCursorPosCallback(window, cursor_pos_redirect);
    glfwSetMouseButtonCallback(window, mouse_button_pressed_redirect);
    glfwSetScrollCallback(window, scroll_redirect);
    glfwSwapInterval(0);  // Disable vsync
    logger.info("Created OpenGL window");
}
