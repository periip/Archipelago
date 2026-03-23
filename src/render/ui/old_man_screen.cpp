#include "old_man_screen.hpp"

#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/randomizer.hpp"
#include "core/sound_engine.hpp"
#include "GLFW/glfw3.h"
#include "systems/main_puzzle_system.hpp"
#include "systems/proximity_system.hpp"
#include "systems/render_system.hpp"

OldManScreen::OldManScreen() {
    const std::string path = config_path("old_man_lines.json");
    try {
        Config cfg(path);
        lines = cfg.get<std::vector<std::string>>("lines");
    } catch (...) {
        lines.emplace_back("Go away! I'm busy...");
    }
    on_key_pressed.listen(this, &OldManScreen::handle_key);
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
    if (MainPuzzleSystem::get_instance()->get_completed_puzzles() >= 2) {
        lines = {"Congratulations, you've completed my puzzles...", "Now, get your reward.."};
        loop = false;
    } else {
        Randomizer::shuffle(lines);
        loop = true;
    }
}

void OldManScreen::next_line() {
    const double now = glfwGetTime();
    if (lines.empty() || (now - last_sound_time) < 2.0) {
        return;
    }
    last_sound_time = now;
    SoundEngine::get_instance()->play_sound_random("misc/old_man", 0.5f);
    if (loop) {
        line_idx = (line_idx + 1) % static_cast<int>(lines.size());
    } else if (line_idx + 1 == static_cast<int>(lines.size())) {
        hide();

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
    rs->draw_text_screen_space("Old Man", "SourceSansPro-Regular", cx, cy + bh * 0.28f, 0.42f, NAME_COLOUR);

    // line
    if (MainPuzzleSystem::get_instance()->get_completed_puzzles() >= 2) {
        rs->draw_text_screen_space(lines[line_idx], "SourceSansPro-Regular", cx, cy - bh * 0.05f, 0.52f,
                                   DIALOGE_COLOUR);
        registry.npcs.for_each([&](const Entity& entity, const auto& npc) {
            if (npc.name == "Final Chest" && !registry.interactables.has(entity)) {
                registry.interactables.emplace(entity);
            }
        });
    } else {
        const std::string& line = lines.empty() ? "Hello there" : lines[line_idx];
        rs->draw_text_screen_space(line, "SourceSansPro-Regular", cx, cy - bh * 0.05f, 0.52f, DIALOGE_COLOUR);
    }

    // close hint
    rs->draw_text_screen_space("[SPACE] Next  [E] Close", "SourceSansPro-Regular", cx, cy - bh * 0.3f, 0.35f,
                               HINT_COLOUR);
}

void OldManScreen::on_button_click(const std::string& /*label*/) {
    // stub
}
