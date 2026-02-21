#include "user_interface.hpp"

#include "../../ext/imgui/imgui.h"
#include "../../ext/imgui/imgui_impl_glfw.h"
#include "../../ext/imgui/imgui_impl_opengl3.h"
#include "../../systems/render_system.hpp"
#include "core/event.hpp"
#include "notifications.hpp"

void UserInterface::initialize(GLFWwindow* window) {
    logger = Logger("ImGui", LoggerCategory::Render);
    logger.info("Initializing ImGui...");

    // Create windows
    crafting_window.initialize();
    inventory_window.initialize();

    // Initialize ImGui state
    show_inventory_window = false;
    show_crafting_window = false;
    balls_test = false;

    // Create ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();        // Creates the main ImGui context (required before
                                   // any ImGui calls!)
    ImGuiIO& io = ImGui::GetIO();  // Not using it yet, but good to have it

    // Scale everything by a number (makes the font bigger)
    io.FontGlobalScale = 1.5f;  // 1.0 = normal, 2.0 = double size, etc

    // Setup ImGui style
    ImGui::StyleColorsDark();  // using dark theme? <- can change later

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);  // Connects ImGui to GLFW window, true: install GLFW
    // callbacks (ImGui will receive keyboard/mouse input)
    ImGui_ImplOpenGL3_Init("#version 330");

    // Subscribe to keyboard events for UI toggling
    key_listener_id = on_key_pressed.listen(this, &UserInterface::on_key);
    logger.info("Registered key listener with ID: %d", key_listener_id);

    logger.info("ImGui initialized successfully");
}

UserInterface::~UserInterface() {
    // Unsubscribe from events when clean up
    if (key_listener_id != -1) {
        on_key_pressed.remove(key_listener_id);
        key_listener_id = -1;
    }

    // shutdown ui before the window (ImGui needs the OpenGL
    // context to still be alive when it cleans up)

    logger.info("Shutting down ImGui...");

    ImGui_ImplOpenGL3_Shutdown();  // Cleans up the OpenGL3 rendering backend,
    // frees OpenGL resources (buffers, textures,
    // shaders)
    ImGui_ImplGlfw_Shutdown();  // Cleans up the GLFW backend, removes GLFW
    // callbacks
    ImGui::DestroyContext();  // Destroys the main ImGui context, frees all
    // ImGui memory

    logger.info("ImGui shutdown complete");
}

// placeholder for the build to succeed
void UserInterface::render() {
    // Safety check
    if (ImGui::GetCurrentContext() == nullptr) {
        return;
    }

    // Start new ImGui frame, prepares ImGui for receiving UI commands
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // TODO(jeanette): UI: add UI windows here
    if (show_inventory_window) {
        inventory_window.draw(show_inventory_window);
    }
    if (show_crafting_window) {
        crafting_window.draw(show_crafting_window);
    }
    if (balls_test) {
        ShowNotification("my balls", "balling", 500);
        RenderNotifications();
    }

    // Render ImGui
    // Converts UI commands into draw data
    ImGui::Render();
    // Draws ImGui using OpenGL (must be called after game rendering is done!)
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// ImGui keyboard handler
void UserInterface::on_key(int key, int /*scancode*/, int action, int /*mods*/) {
    // Only respond to key press (not release or repeat)
    if (action != GLFW_PRESS) {
        return;
    }

    switch (key) {
        case GLFW_KEY_Q:  // "Q" for inventory
            // if closed, open; if opened, close
            show_inventory_window = !show_inventory_window;
            logger.info("Inventory window %s", show_inventory_window ? "opened" : "closed");
            break;

        case GLFW_KEY_C:  // "C" for crafting menu

            // if closed, open; if opened, close
            show_crafting_window = !show_crafting_window;
            logger.info("Crafting window %s", show_crafting_window ? "opened" : "closed");
            break;

        case GLFW_KEY_T:  // 'T' for testing balls
            balls_test = !balls_test;
            logger.info("Notification displayed");
            break;
        default:
            // Ignore other keys for now
            break;
    }
}
