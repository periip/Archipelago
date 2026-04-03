#include "core/common.hpp"
#include "core/event.hpp"
#include "core/utilities.hpp"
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
    glfwWindowHint(GLFW_RESIZABLE, GL_TRUE);
    // CK: setting GLFW_SCALE_TO_MONITOR to true will rescale window but then
    // you must handle different scalings glfwWindowHint(GLFW_SCALE_TO_MONITOR,
    // GL_TRUE);		// GLFW 3.3+
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GL_FALSE);  // GLFW 3.3+

    int window_width = config.get<int>("resolution", "width");
    int window_height = config.get<int>("resolution", "height");
    GLFWmonitor* monitor = nullptr;

    const bool launch_fullscreen = config.get_optional<bool>("window", "fullscreen").value_or(false);
    if (launch_fullscreen) {
        monitor = glfwGetPrimaryMonitor();
        if (monitor == nullptr) {
            logger.warn(
                "Fullscreen launch requested, but primary monitor was not found. Falling back to windowed mode");
        } else {
            const GLFWvidmode* monitor_mode = glfwGetVideoMode(monitor);
            if (monitor_mode == nullptr) {
                logger.warn(
                    "Fullscreen launch requested, but monitor mode was not available. Falling back to windowed mode");
                monitor = nullptr;
            } else {
                window_width = monitor_mode->width;
                window_height = monitor_mode->height;
            }
        }
    }

    // Create the main window with title "Archipelago" (for rendering, keyboard, and mouse input)
    window = glfwCreateWindow(window_width, window_height, "Archipelago", monitor, nullptr);
    if (window == nullptr) {
        logger.fatal("Failed to create GLFW window");
        return;
    }

    glfwSetWindowUserPointer(window, this);

    // for mac ui: store initial logical window size (separate from framebuffer size)
    this->window_width = window_width;
    this->window_height = window_height;

    auto window_size_redirect = [](GLFWwindow* wnd, int w, int h) {
        auto* rs = static_cast<RenderSystem*>(glfwGetWindowUserPointer(wnd));
        rs->window_width = w;
        rs->window_height = h;
    };
    glfwSetWindowSizeCallback(window, window_size_redirect);

    // Setting callbacks to member functions (that's why the redirect is needed)
    // Input is handled using GLFW, for more info see
    // http://www.glfw.org/docs/latest/input_guide.html
    auto key_redirect = [](GLFWwindow* /*wnd*/, int key, int scancode, int action, int mods) {
        on_key_pressed.dispatch(key, scancode, action, mods);
    };
    auto cursor_pos_redirect = [](GLFWwindow* /*wnd*/, double x, double y) { ::on_mouse_move.dispatch(x, y); };
    auto mouse_button_pressed_redirect = [](GLFWwindow* /*wnd*/, int button, int action, int mods) {
        on_mouse_button.dispatch(button, action, mods);
    };
    auto scroll_redirect = [](GLFWwindow* /*wnd*/, double xoffset, double yoffset) {
        on_scroll.dispatch(xoffset, yoffset);
    };
    auto framebuffer_resize_redirect = [](GLFWwindow* /*wnd*/, int fb_width, int fb_height) {
        on_resize.dispatch(fb_width, fb_height);
    };

    glfwSetKeyCallback(window, key_redirect);
    glfwSetCursorPosCallback(window, cursor_pos_redirect);
    glfwSetMouseButtonCallback(window, mouse_button_pressed_redirect);
    glfwSetScrollCallback(window, scroll_redirect);
    glfwSetFramebufferSizeCallback(window, framebuffer_resize_redirect);

    Image image(texture_path("ui/cursor_none.png"));
    GLFWimage glfw_image{image.get_width(), image.get_height(), image.get_raw_data()};
    GLFWcursor* cursor = glfwCreateCursor(&glfw_image, 0, 0);
    if (cursor == nullptr) {
        logger.error("Failed to create a cursor for the game.");
    }
    glfwSetCursor(window, cursor);

    glfwSwapInterval(0);  // Disable vsync
    logger.info("Created OpenGL window (%s, %dx%d)", monitor == nullptr ? "windowed" : "fullscreen", window_width,
                window_height);
}
