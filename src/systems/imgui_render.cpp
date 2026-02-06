#include "systems/render_system.hpp"
#include "imgui.h" // Core ImGui functions
#include "imgui_impl_glfw.h" // GLFW backend (handles window/input)
#include "imgui_impl_opengl3.h" // OpenGL3 backend (handles rendering)
#include "core/glad.hpp" // for GLFW key constants

void RenderSystem::imgui_initialize() {
    logger.info("Initializing ImGui...");
    
    // Create ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext(); // Creates the main ImGui context (required before any ImGui calls!)
    ImGuiIO& io = ImGui::GetIO(); // Not using it yet, but good to have it
    
    // Setup ImGui style
    ImGui::StyleColorsDark(); // using dark theme? <- can change later
    
    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true); // Connects ImGui to GLFW window, true: install GLFW callbacks (ImGui will receive keyboard/mouse input)
    ImGui_ImplOpenGL3_Init("#version 330");
    
    logger.info("ImGui initialized successfully");
}

void RenderSystem::imgui_shutdown() {

    logger.info("Shutting down ImGui...");
    
    ImGui_ImplOpenGL3_Shutdown(); // Cleans up the OpenGL3 rendering backend, frees OpenGL resources (buffers, textures, shaders)
    ImGui_ImplGlfw_Shutdown(); // Cleans up the GLFW backend, removes GLFW callbacks
    ImGui::DestroyContext(); // Destroys the main ImGui context, frees all ImGui memory
    
    logger.info("ImGui shutdown complete");
}

// placeholder for the build to succeed
void RenderSystem::imgui_render() {

    // Safety check
    if (ImGui::GetCurrentContext() == nullptr) {
        return;
    }

    // Start new ImGui frame, prepares ImGui for receiving UI commands
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    
    // TODO UI: add UI windows here
    // ========================= Inventory Window ("I" key) ==================================================
    if (show_inventory_window) { // Allows ImGui to add a close button (X) that automatically sets it to false
        ImGui::Begin("Inventory", &show_inventory_window); // Window title as "Inventory"
        ImGui::Text("This is the Inventory window!");
        ImGui::Text("Press 'I' again to close");
        ImGui::Separator(); // a horizontal line
        // ImGui::Text("Items will be displayed here...");

        // Raw materials:
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Resources: #"); // yellow
        ImGui::BulletText("Wood: 12");
        ImGui::BulletText("Stone: 8");
        ImGui::BulletText("Iron: 3");
        
        ImGui::Spacing();

        // Tools:
        ImGui::TextColored(ImVec4(0.5f, 0.8f, 1.0f, 1.0f), "Tools: #"); // light-blue
        ImGui::BulletText("Wooden Axe (Durability(? maybe no Durability?): 45/100)");
        ImGui::BulletText("Stone Pickaxe (Durability: 78/100)");
        
        ImGui::Spacing();

        ImGui::Separator();

        ImGui::End();
    }
    
    // ========================= Crafting Window ("C" key) ==================================================
    if (show_crafting_window) {
        ImGui::Begin("Crafting Menu", &show_crafting_window); // Window title as "Crafting"
        ImGui::Text("This is the Crafting window!");
        ImGui::Text("Press 'C' again to close");
        ImGui::Separator(); // a horizontal line
        // ImGui::Text("Items and Crafting Recipes will be displayed here...");

        // Recipe 1:
        ImGui::Text("Wooden Axe");
        ImGui::Indent();
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Requires:"); // light gray
        ImGui::BulletText("Wood x5");
        if (ImGui::Button("Craft Wooden Axe!")) {
            logger.info("Crafting Wooden Axe!");
        }
        ImGui::Unindent();
        
        ImGui::Spacing();
        ImGui::Separator();

        // Recipe 2:
        ImGui::Text("Stone Pickaxe");
        ImGui::Indent();
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Requires: "); // light gray
        ImGui::BulletText("Wood x3/5");
        ImGui::BulletText("Stone x10/8");
        // disabled button example
        // if (ImGui::Button("Craft Stone Pickaxe!")) {
        //     logger.info("Crafting Stone Pickaxe!");
        // }
        ImGui::BeginDisabled(); // Makes next widgets grayed out
        if (ImGui::Button("Craft Stone Pickaxe (Not enough resources)")) {
            // This won't be clicked while disabled
        }
        ImGui::EndDisabled();
        ImGui::Unindent();
        
        ImGui::Spacing();
        ImGui::Separator();



        ImGui::End();
    }
    
    // Render ImGui
    ImGui::Render(); // Converts UI commands into draw data
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); // Draws ImGui using OpenGL (must be called after game rendering is done!)
}

// ImGui keyboard handler
void RenderSystem::imgui_on_key(int key, int scancode, int action, int mods) {
    // Log every key press for debugging
    logger.info(format("Key event received: key=%d, action=%d", key, action));

    // Only respond to key press (not release or repeat)
    if (action != GLFW_PRESS) {
        return;
    }
    
    switch (key) {
        case GLFW_KEY_I: // "I" for inventory
            show_inventory_window = !show_inventory_window; // if closed, open; if opened, close
            logger.info(format("Inventory window %s", 
                show_inventory_window ? "opened" : "closed"));
            break;
            
        case GLFW_KEY_C: // "C" for crafting menu
            show_crafting_window = !show_crafting_window; // if closed, open; if opened, close
            logger.info(format("Crafting window %s", 
                show_crafting_window ? "opened" : "closed"));
            break;
            
        default:
            // Ignore other keys for now
            break;
    }
}


