#include "user_interface.hpp"

#include "../../ext/imgui/imgui.h"
#include "../../ext/imgui/imgui_impl_glfw.h"
#include "../../ext/imgui/imgui_impl_opengl3.h"
#include "../../systems/hud_system.hpp"
#include "../../systems/notification_system.hpp"
#include "../../systems/render_system.hpp"
#include "crafting_window.hpp"
#include "inventory_window.hpp"
#include "map_window.hpp"
#include "note_window.hpp"

void UserInterface::initialize(GLFWwindow* window) {
    logger = Logger("ImGui", LoggerCategory::Render);
    logger.info("Initializing ImGui...");

    // Create windows
    windows.push_back(std::make_unique<CraftingWindow>());
    windows.push_back(std::make_unique<InventoryWindow>());
    windows.push_back(std::make_unique<MapWindow>());
    windows.push_back(std::make_unique<NoteWindow>());

    // Initialize windows
    for (const auto& ptr : windows) {
        ptr->initialize();
    }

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

    logger.info("ImGui initialized successfully");
}

UserInterface::~UserInterface() {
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

    RenderSystem* renderer = RenderSystem::get_instance();
    if (renderer->toggle_fps) {
        renderer->render_performance_metrics();
    }

    // Draw windows
    for (const auto& ptr : windows) {
        ptr->draw();
    }

    NotificationSystem::get_instance()->draw_notifications();
    HUDSystem::get_instance()->draw_time_hud();

    // TODO(User Interface): This cannot be ImGUI when we submit but we don't have UI code yet
    if (renderer->is_death_prompt_visible()) {
        const ImVec2 pos = ImVec2(static_cast<float>(renderer->get_window_width()) / 2.f,
                                  static_cast<float>(renderer->get_window_height()) / 4.f);
        ImGui::SetNextWindowPos(pos, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowBgAlpha(8.f);
        ImGui::Begin("DeathPrompt", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings);
        ImGui::SetWindowFontScale(2.0f);
        ImGui::TextUnformatted("You Died");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::Spacing();
        ImGui::TextUnformatted("Press any key to respawn");
        ImGui::End();
    }

    // Render ImGui
    // Converts UI commands into draw data
    ImGui::Render();
    // Draws ImGui using OpenGL (must be called after game rendering is done!)
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
