#include <chrono>
#include <iostream>

#include "core/common.hpp"
#include "core/logger.hpp"
#include "systems/systems.hpp"

struct Position {
    float x;
    float y;

    Position(float x = 0, float y = 0) : x(x), y(y) {}
};

// Debugging
namespace {
void glfw_err_cb(int error, const char* desc) {
    std::cerr << error << ": " << desc << std::endl;
}
}  // namespace

GLFWwindow* create_window() {
    ///////////////////////////////////////
    // Initialize GLFW
    glfwSetErrorCallback(glfw_err_cb);
    if (!glfwInit()) {
        std::cerr << "ERROR: Failed to initialize GLFW in world_system.cpp"
                  << std::endl;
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
    auto window =
        glfwCreateWindow(WINDOW_WIDTH_PX, WINDOW_HEIGHT_PX,
                         "Towers vs Invaders Assignment", nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "ERROR: Failed to glfwCreateWindow in world_system.cpp"
                  << std::endl;
        return nullptr;
    }

    // Setting callbacks to member functions (that's why the redirect is needed)
    // Input is handled using GLFW, for more info see
    // http://www.glfw.org/docs/latest/input_guide.html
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

    return window;
}

int main() {
    std::ifstream f(PROJECT_SOURCE_DIR + std::string("configs/core.json"));
    json data = json::parse(f);
    std::cout << "Version: " << data["version"] << std::endl;

    Logger main_logger("main");
    main_logger.info("Logger initialized");
    main_logger.trace("Trace shouldn't be printed with default logging level");

    auto window = create_window();
    glfwMakeContextCurrent(window);
    const int is_fine = gl3w_init();
    assert(is_fine == 0);

    // Create a frame buffer
    GLuint frame_buffer = 0;
    glGenFramebuffers(1, &frame_buffer);
    glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);
    gl_has_errors();

    // For some high DPI displays (ex. Retina Display on Macbooks)
    // https://stackoverflow.com/questions/36672935/why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-value
    int frame_buffer_width_px, frame_buffer_height_px;
    glfwGetFramebufferSize(
        window, &frame_buffer_width_px,
        &frame_buffer_height_px);  // Note, this will be 2x the resolution given
                                   // to glfwCreateWindow on retina displays
    if (frame_buffer_width_px != WINDOW_WIDTH_PX) {
        printf(
            "WARNING: retina display! "
            "https://stackoverflow.com/questions/36672935/"
            "why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-"
            "value\n");
        printf("glfwGetFramebufferSize = %d,%d\n", frame_buffer_width_px,
               frame_buffer_height_px);
        printf("requested window width,height = %d,%d\n", WINDOW_WIDTH_PX,
               WINDOW_HEIGHT_PX);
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

    WorldSystem::get_instance()->initialize(0.0f, 1.0f);
    HelloSystem::get_instance()->initialize(1, 1000.f);
	Logger logger("Main");

    auto pt = std::chrono::high_resolution_clock::now();
    while (!glfwWindowShouldClose(window)) {
        // --- Rendering commands go here (e.g., glClearColor, glClear,
        // glBegin/glEnd) ---

        // Swap front and back buffers (displays the rendered image)
        glfwSwapBuffers(window);

        // Poll for and process events (keyboard/mouse input, window resizing,
        // etc.)
        glfwPollEvents();

		auto nt = std::chrono::high_resolution_clock::now();
        float elapsed_ms =
            (float)(std::chrono::duration_cast<std::chrono::milliseconds>(nt - pt))
                .count();
		WorldSystem::get_instance()->step(elapsed_ms);
        pt = nt;

    }
    glfwDestroyWindow(window);
    glfwTerminate();

    entt::registry registry;
    for (auto i = 0; i < 5; i++) {
        const auto entity = registry.create();
        registry.emplace<Position>(entity, i + 1, (i + 1) * (i + 1));
    }

    auto view = registry.view<Position>();
    for (auto entity : view) {
        auto [position] = view.get(entity);
        std::cout << position.x << ' ' << position.y << std::endl;
    }

    std::cout << "Hello World" << std::endl;
    return 0;
}