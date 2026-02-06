#include "user_interface.hpp"

#include "../../ext/imgui/imgui.h"
#include "../../ext/imgui/imgui_impl_glfw.h"
#include "../../ext/imgui/imgui_impl_opengl3.h"
#include "../../systems/render_system.hpp"
#include "core/event.hpp"

void UserInterface::initialize(GLFWwindow* window) {
    logger = Logger("ImGui");
    logger.info("Initializing ImGui...");

    // Initialize ImGui state
    show_inventory_window = false;
    show_crafting_window = false;
    // show_inventory_window = true; // for testing
    // show_crafting_window = true; // for testing

    // Create ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();  // Creates the main ImGui context (required before
                             // any ImGui calls!)
    ImGuiIO& io = ImGui::GetIO();  // Not using it yet, but good to have it

    // Scale everything by a number (makes the font bigger)
    io.FontGlobalScale = 1.5f;  // 1.0 = normal, 2.0 = double size, etc
    // Setup ImGui style
    ImGui::StyleColorsDark();  // using dark theme? <- can change later

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(
        window, true);  // Connects ImGui to GLFW window, true: install GLFW
                        // callbacks (ImGui will receive keyboard/mouse input)
    ImGui_ImplOpenGL3_Init("#version 330");

    // Subscribe to keyboard events for UI toggling
    key_listener_id = on_key_pressed.listen(this, on_key);
    logger.info(format("Registered key listener with ID: %d", key_listener_id));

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

    // TODO UI: add UI windows here
    // ========================= Inventory Window ("I" key)
    // ==================================================
    if (show_inventory_window) {  // Allows ImGui to add a close button (X) that
                                  // automatically sets it to false
        ImGui::Begin("Inventory",
                     &show_inventory_window);  // Window title as "Inventory"
        ImGui::Text("This is the Inventory window!");
        ImGui::Text("Press 'I' again to close");
        ImGui::Separator();  // a horizontal line
        // ImGui::Text("Items will be displayed here...");

        // Raw materials:
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f),
                           "Resources: #");  // yellow

        // Begin scrollable child window
        ImGui::BeginChild(
            "ResourceList", ImVec2(0, 200),
            true);  // height 200px: if content exceeds 200px, scroller shows up
        // List of resources
        ImGui::BulletText("Wood: 12");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x -
                        50);  // positioned from right
        if (ImGui::SmallButton("Drop##wood")) {
            logger.info("Drop Wood button clicked!");
        }
        ImGui::BulletText("Stone: 8");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
        if (ImGui::SmallButton("Drop##stone")) {
            logger.info("Drop Stone button clicked!");
        }
        ImGui::BulletText("Iron: 3");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
        if (ImGui::SmallButton("Drop##iron")) {
            logger.info("Drop Iron button clicked!");
        }
        ImGui::BulletText("Berry: 6");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
        if (ImGui::SmallButton("Drop##berry")) {
            logger.info("Drop Berry button clicked!");
        }
        ImGui::BulletText("Fiber: 2");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
        if (ImGui::SmallButton("Drop##fiber")) {
            logger.info("Drop Fiber button clicked!");
        }
        ImGui::BulletText("Coconut: 1");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
        if (ImGui::SmallButton("Drop##coconut")) {
            logger.info("Drop Coconut button clicked!");
        }
        ImGui::BulletText("Coal: 4");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
        if (ImGui::SmallButton("Drop##coal")) {
            logger.info("Drop Coal button clicked!");
        }
        ImGui::BulletText("Unobtainium: 0(hmmmm...)");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
        if (ImGui::SmallButton("Drop##unobtainium")) {
            logger.info("Drop Unobtainium button clicked!");
        }
        ImGui::BulletText("Suspicious goo: 88");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
        if (ImGui::SmallButton("Drop##suspiciousgoo")) {
            logger.info("Drop Suspicious goo button clicked!");
        }
        ImGui::BulletText("Weird paper: 1");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
        if (ImGui::SmallButton("Drop##weird paper")) {
            logger.info("Drop Weird paper button clicked!");
        }
        ImGui::BulletText("Wolve skin: 6");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
        if (ImGui::SmallButton("Drop##wolveskin")) {
            logger.info("Drop Wolve skin button clicked!");
        }
        ImGui::BulletText("Flower: 9");
        ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
        if (ImGui::SmallButton("Drop##flower")) {
            logger.info("Drop Flower button clicked!");
        }

        ImGui::EndChild();  // End scrollable region

        ImGui::Spacing();

        // Tools:
        ImGui::TextColored(ImVec4(0.5f, 0.8f, 1.0f, 1.0f),
                           "Tools: #");  // light-blue
        ImGui::BeginChild("ToolList", ImVec2(0, 100), true);

        ImGui::BulletText(
            "Wooden Axe (Durability(? maybe no Durability?): 45/100)");
        ImGui::BulletText("Stone Pickaxe (Durability: 78/100)");
        ImGui::BulletText("Yeti Waterbottle (Durability: 67/100)");

        ImGui::EndChild();

        ImGui::Spacing();
        ImGui::Separator();

        ImGui::End();
    }

    // ========================= Crafting Window ("C" key)
    // ==================================================
    if (show_crafting_window) {
        ImGui::Begin("Crafting Menu",
                     &show_crafting_window);  // Window title as "Crafting"
        ImGui::Text("This is the Crafting window!");
        ImGui::Text("Press 'C' again to close");
        ImGui::Separator();  // a horizontal line
        // ImGui::Text("Items and Crafting Recipes will be displayed here...");

        // Recipe 1:
        ImGui::Text("Wooden Axe");
        ImGui::Indent();
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                           "Requires:");  // light gray
        ImGui::BulletText("Wood x5/5");
        if (ImGui::Button("Craft Wooden Axe!")) {
            logger.info("Crafting Wooden Axe!");
        }
        ImGui::Unindent();

        ImGui::Spacing();
        ImGui::Separator();

        // Recipe 2:
        ImGui::Text("Stone Pickaxe");
        ImGui::Indent();
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                           "Requires: ");  // light gray
        ImGui::BulletText("Wood x3/5");
        ImGui::BulletText("Stone x10/8");
        // disabled button example
        // if (ImGui::Button("Craft Stone Pickaxe!")) {
        //     logger.info("Crafting Stone Pickaxe!");
        // }
        ImGui::BeginDisabled();  // Makes next widgets grayed out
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
    ImGui::Render();  // Converts UI commands into draw data
    ImGui_ImplOpenGL3_RenderDrawData(
        ImGui::GetDrawData());  // Draws ImGui using OpenGL (must be called
                                // after game rendering is done!)
}

// ImGui keyboard handler
void UserInterface::on_key(int key, int scancode, int action, int mods) {
    // Log every key press for debugging
    logger.info(format("Key event received: key=%d, action=%d", key, action));

    // Only respond to key press (not release or repeat)
    if (action != GLFW_PRESS) {
        return;
    }

    switch (key) {
        case GLFW_KEY_I:  // "I" for inventory
            show_inventory_window =
                !show_inventory_window;  // if closed, open; if opened, close
            logger.info(format("Inventory window %s",
                               show_inventory_window ? "opened" : "closed"));
            break;

        case GLFW_KEY_C:  // "C" for crafting menu
            show_crafting_window =
                !show_crafting_window;  // if closed, open; if opened, close
            logger.info(format("Crafting window %s",
                               show_crafting_window ? "opened" : "closed"));
            break;

        default:
            // Ignore other keys for now
            break;
    }
}
