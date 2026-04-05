#include "old_man_screen.hpp"

#include <core/player.hpp>

#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/randomizer.hpp"
#include "core/sound_engine.hpp"
#include "core/utilities.hpp"
#include "GLFW/glfw3.h"
#include "systems/notification_system.hpp"
#include "systems/proximity_system.hpp"
#include "systems/render_system.hpp"

namespace {
bool has_pie_items() {
    return g_player.has_items("WATERMELON") && g_player.has_items("CLOVER_LEAF") && g_player.has_items("GLOWING_DUST");
}

void remove_pie_items() {
    g_player.remove_items("WATERMELON", 1);
    g_player.remove_items("CLOVER_LEAF", 1);
    g_player.remove_items("GLOWING_DUST", 1);
}
}  // namespace

OldManScreen::OldManScreen() {
    const std::string path = config_path("old_man_lines.json");
    std::vector<std::string> mumble_lines, ending_lines, tutorial_lines;
    try {
        Config cfg(path);
        mumble_lines = cfg.get<std::vector<std::string>>("mumble_lines");
        ending_lines = cfg.get<std::vector<std::string>>("ending_lines");
        tutorial_lines = cfg.get<std::vector<std::string>>("tutorial_lines");
    } catch (...) {
        mumble_lines.emplace_back("Go away! I'm busy...");
        ending_lines.emplace_back("Congratulations, you've completed my puzzles...");
        tutorial_lines.emplace_back("Here, take this pie, it should restore your strength...");
    }
    lines = {tutorial_lines, mumble_lines, ending_lines};
    on_key_pressed.listen(this, &OldManScreen::handle_key);
    on_mouse_button.listen(this, &OldManScreen::handle_mouse);
}

void OldManScreen::show() {
    if (active) {
        return;
    }
    active = true;
    buttons.clear();
    Game::get_instance()->state = Game::State::PAUSED;

    SoundEngine::get_instance()->play_sound_random("misc/old_man", 0.5f);

    line_idx = 0;
    if (!Game::get_instance()->tutorial_goals[TutorialGoalId::RESTORE_STRENGTH].completed) {
        dialogue_idx = 0;
        loop = false;
    } else if (has_pie_items()) {
        dialogue_idx = 2;
        loop = false;
    } else {
        dialogue_idx = 1;
        Randomizer::shuffle(lines[0]);
        loop = true;
    }
}

void OldManScreen::next_line() {
    const double now = glfwGetTime();
    if (lines.empty() || (now - last_sound_time) < 0.05) {
        return;
    }

    if ((now - last_sound_time) >= 2.0f) {
        last_sound_time = now;
        SoundEngine::get_instance()->play_sound_random("misc/old_man", 0.5f);
    }

    if (loop) {
        line_idx = (line_idx + 1) % static_cast<int>(lines[dialogue_idx].size());
    } else if (line_idx + 1 == static_cast<int>(lines[dialogue_idx].size())) {
        // if not looping and at the end of the lines, close the dialogue
        hide();

        // if this was the tutorial dialogue, give the player the tutorial items
        if (!Game::get_instance()->tutorial_goals[TutorialGoalId::RESTORE_STRENGTH].completed && dialogue_idx == 0) {
            g_player.add_items("OLD_MANS_PIE", 1);
            g_player.add_note("PIE_RECIPIE");
            NotificationSystem::create_notification("Old Man's Pie");
            NotificationSystem::create_notification("Note");
        }

        if (has_pie_items()) {
            registry.npcs.for_each([&](const Entity& entity, const auto& npc) {
                constexpr Outline IMPORTANT_ITEM_OUTLINE = {2.f, vec4(0.56f, 0.35f, 0.83f, 1.f)};
                if (npc.name == "Final Chest" && !registry.interactables.has(entity)) {
                    registry.interactables.emplace(entity);
                    registry.outlines.emplace(entity, IMPORTANT_ITEM_OUTLINE);
                }
                // Re-add the old mans outline at the end of the game
                if (npc.name == "Old Man" && !registry.outlines.has(entity)) {
                    registry.outlines.emplace(entity, IMPORTANT_ITEM_OUTLINE);
                }
            });
            remove_pie_items();
        }

        // Remove the old mans outline until the player gets the pie again
        registry.npcs.for_each([&](const Entity& entity, const auto& npc) {
            if (npc.name == "Old Man") {
                registry.outlines.remove(entity);
            }
        });
    } else {
        line_idx++;
    }
}

void OldManScreen::handle_key(int key, int, int action, int) {
    if (action == GLFW_RELEASE) {
        if (active) {
            if (key == GLFW_KEY_SPACE) {
                next_line();
            } else if (key == GLFW_KEY_E || key == GLFW_KEY_ESCAPE) {
                hide();
            }
        } else {
            if (key == GLFW_KEY_E) {
                Entity old_man(0);
                registry.npcs.for_each([&](const Entity& entity, const auto& npc) {
                    if (npc.name == "Old Man") {
                        old_man = entity;
                    }
                });
                if (registry.nearests.has(old_man)) {
                    ProximitySystem::get_instance()->clear_all_nearest();
                    show();
                }
            }
        }
    }
}

void OldManScreen::handle_mouse(int button, int action, int) {
    if (action == GLFW_RELEASE && button == GLFW_MOUSE_BUTTON_LEFT) {
        if (active) {
            next_line();
        }
    }
}

void OldManScreen::hide() {
    if (!active) {
        return;
    }
    active = false;
    buttons.clear();
    Game::get_instance()->state = Game::State::PLAYING;
}

void OldManScreen::draw() {
    if (!active) {
        return;
    }

    auto* rs = RenderSystem::get_instance();
    const auto W = static_cast<float>(rs->get_window_width());
    const auto H = static_cast<float>(rs->get_window_height());

    // dialogue bar
    const float bw = W * 0.7f;
    const float bh = H * 0.18f;
    const float cx = W * 0.5f;
    const float cy = bh * 0.5f + 20.f;

    draw_panel(cx, cy, bw, bh);

    // name tag
    rs->draw_text_screen_space("Old Man", "SourceSansPro-Regular", cx, cy + bh * 0.28f, 0.5f, NAME_COLOUR);

    // line
    assert(!lines.empty());
    const std::string& line = lines[dialogue_idx][line_idx];
    rs->draw_text_screen_space(line, "SourceSansPro-Regular", cx, cy - bh * 0.05f, 0.52f, DIALOGE_COLOUR);

    // close hint
    rs->draw_text_screen_space("[SPACE] Next  [E] Close", "SourceSansPro-Regular", cx, cy - bh * 0.3f, 0.5f,
                               PARCHMENT_GOLD);
}

void OldManScreen::on_button_click(const std::string& /*label*/) {
    // stub
}
