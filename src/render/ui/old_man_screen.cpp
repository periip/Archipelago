#include "old_man_screen.hpp"

#include "core/ecs/registry.hpp"
#include "core/glad.hpp"
#include "core/randomizer.hpp"
#include "systems/main_puzzle_system.hpp"
#include "systems/render_system.hpp"

OldManScreen::OldManScreen() {
    const std::string path = config_path("old_man_lines.json");
    try {
        Config cfg(path);
        lines = cfg.get<std::vector<std::string>>("lines");
    } catch (...) {
        lines.emplace_back("Go away! I'm busy...");
    }
}

void OldManScreen::show() {
    if (active) {
        return;
    }
    active = true;
    register_listeners();
    buttons.clear();

    if (!lines.empty()) {
        line_idx = Randomizer::get_random_int(0, static_cast<int>(lines.size()) - 1);
        used_indices.insert(line_idx);
    }
}

void OldManScreen::next_line() {
    if (lines.empty()) {
        return;
    }

    // reset if all lines have been shown
    if (used_indices.size() >= lines.size()) {
        used_indices.clear();
    }

    int next;
    do {
        next = Randomizer::get_random_int(0, static_cast<int>(lines.size()) - 1);
    } while (used_indices.count(next));

    line_idx = next;
    used_indices.insert(line_idx);
}

void OldManScreen::handle_key(int key, int /*action*/) {
    if (key == GLFW_KEY_SPACE) {
        next_line();
    }
}

void OldManScreen::hide() {
    if (!active) {
        return;
    }
    active = false;
    unregister_listeners();
    buttons.clear();
    Game::get_instance()->state = Game::State::PLAYING;
    registry.interacteds.clear();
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

    const float hint_y = cy - bh * 0.3f;
    const float hint_scale = 0.35f;

    draw_panel(cx, cy, bw, bh);

    // name tag
    rs->draw_text_screen_space("Old Man", "SourceSansPro-Regular", cx, cy + bh * 0.28f, 0.42f, NAME_COLOUR);

    // line
    if (MainPuzzleSystem::get_instance()->get_completed_puzzles() >= 2) {
        rs->draw_text_screen_space("Congratulations, you've completed my puzzles... Now, get your reward..",
                                   "SourceSansPro-Regular", cx, cy - bh * 0.05f, 0.52f, DIALOGE_COLOUR);
        registry.npcs.for_each([&](const Entity& entity, const auto& npc) {
            if (npc.name == "Old Man" && registry.interactables.has(entity)) {
                registry.interactables.remove(entity);
            } else if (npc.name == "Final Chest" && !registry.interactables.has(entity)) {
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

void OldManScreen::on_button_click(const std::string& label) {
    // stub
}
