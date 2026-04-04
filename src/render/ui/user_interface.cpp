#include "user_interface.hpp"

#include "../../core/game.hpp"
#include "../../ext/imgui/imgui.h"
#include "../../ext/imgui/imgui_impl_glfw.h"
#include "../../ext/imgui/imgui_impl_opengl3.h"
#include "../../systems/hud_system.hpp"
#include "../../systems/notification_system.hpp"
#include "../../systems/render_system.hpp"
#include "../../systems/repair_system.hpp"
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
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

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
    if (renderer->toggle_fps && Game::get_instance()->state != Game::State::PAUSED) {
        renderer->render_performance_metrics();
    }

    // Draw windows
    for (const auto& ptr : windows) {
        ptr->draw();
    }

    NotificationSystem::get_instance()->draw_notifications();
    RepairSystem::get_instance()->draw();

    if (Game::get_instance()->state == Game::State::PLAYING) {
        HUDSystem::get_instance()->draw_time_hud();

        // hardcoded on assuming craftwindow is always first
        bool any_other_open = false;
        for (size_t i = 1; i < windows.size(); i++) {
            if (windows.at(i)->is_open()) {
                any_other_open = true;
            }
        }
        if (!any_other_open && !g_player.dead()) {
            auto* crafting = dynamic_cast<CraftingWindow*>(windows.at(0).get());
            crafting->draw_locked_recipes();
        }
    }

    death_screen.draw();

    // Render ImGui
    // Converts UI commands into draw data
    ImGui::Render();
    // Draws ImGui using OpenGL (must be called after game rendering is done!)
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool UserInterface::check_imgui_wants_mouse() {
    return ImGui::GetIO().WantCaptureMouse;
}

void UserInterface::reset_windows() {
    for (const auto& ptr : windows) {
        ptr->reset();
    }
}

// assumes craftwindow is first
void UserInterface::reset_crafting_window() {
    auto* crafting = dynamic_cast<CraftingWindow*>(windows.at(0).get());
    crafting->reset_locked_recipes();
}

NoteWindow& UserInterface::get_note_window() {
    // NoteWindow is the 4th window (see initialize)
    return *dynamic_cast<NoteWindow*>(windows.at(3).get());
}
