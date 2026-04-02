#include "demo_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/player.hpp"
#include "core/spawn_point_generator.hpp"
#include "core/world_init.hpp"
#include "GLFW/glfw3.h"
#include "puzzle/flashlight_puzzle_system.hpp"
#include "puzzle/moon_puzzle_system.hpp"
#include "puzzle/music_memory_puzzle_system.hpp"
#include "render/animation_state_handler.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "tween/keyframes.hpp"

void DemoSystem::initialize(const int a_priority) {
    for (int i = 0; i < static_cast<int>(TutorialGoalId::COUNT); ++i) {
        Game::get_instance()->tutorial_goals[static_cast<TutorialGoalId>(i)] = {Entity()};
    }

    key_listener_id = on_key_pressed.listen(this, &DemoSystem::on_key);
    mouse_button_listener_id = on_mouse_button.listen(this, &DemoSystem::on_click);
    scroll_listener_id = ::on_scroll.listen(this, &DemoSystem::on_scroll);
    resize_listener_id = on_resize.listen(this, &DemoSystem::on_window_resize);

    reset();

    GameSystem::initialize(a_priority);
}

DemoSystem::~DemoSystem() {
    if (key_listener_id != -1) {
        on_key_pressed.remove(key_listener_id);
        key_listener_id = -1;
    }
    if (mouse_button_listener_id != -1) {
        on_mouse_button.remove(mouse_button_listener_id);
        mouse_button_listener_id = -1;
    }
    if (scroll_listener_id != -1) {
        ::on_scroll.remove(scroll_listener_id);
        scroll_listener_id = -1;
    }
    if (resize_listener_id != -1) {
        on_resize.remove(resize_listener_id);
        resize_listener_id = -1;
    }
}

void DemoSystem::reset() {
    while (registry.resource_nodes.entities.size() > 0) {
        registry.remove_all_components_of(registry.resource_nodes.entities.back());
    }

    while (registry.ground_nodes.entities.size() > 0) {
        registry.remove_all_components_of(registry.ground_nodes.entities.back());
    }

    while (registry.decorations.entities.size() > 0) {
        registry.remove_all_components_of(registry.decorations.entities.back());
    }

    while (registry.npcs.entities.size() > 0) {
        registry.remove_all_components_of(registry.npcs.entities.back());
    }

    // Remove existing tutorial items
    for (int i = 0; i < static_cast<int>(TutorialGoalId::COUNT); ++i) {
        registry.remove_all_components_of(
            Game::get_instance()->tutorial_goals[static_cast<TutorialGoalId>(i)].hint_entity);
    }

    for (int i = 0; i < static_cast<int>(TutorialGoalId::COUNT); ++i) {
        Game::get_instance()->tutorial_goals[static_cast<TutorialGoalId>(i)] = {Entity()};
    }

    // defined in resource_system.cpp
    spawn();
    // defined in tutorial_system.cpp
    tutorial();
}

void DemoSystem::step(float /*dt*/) {
    step_tutorial();
}

std::string DemoSystem::get_system_name() {
    return "DemoSystem";
}
