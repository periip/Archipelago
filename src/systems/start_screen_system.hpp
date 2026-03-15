#pragma once
#include <string>
#include <vector>

#include "core/ecs/entity.hpp"
#include "systems/game_system.hpp"

struct StartButton {
    std::string label;
    float nx, ny, nw, nh;
    bool hovered = false;
};

class StartScreenSystem : public GameSystem<StartScreenSystem> {
    friend class Singleton<StartScreenSystem>;

    int mouse_move_id = -1;
    int mouse_click_id = -1;

    std::vector<StartButton> buttons;

    bool hit_test(const StartButton& b, float mx, float my) const;
    void handle_click(const std::string& label);
    void draw_button_rect(float cx, float cy, float bw, float bh, bool hovered);

    StartScreenSystem() = default;
    ~StartScreenSystem() override;

public:
    using GameSystem<StartScreenSystem>::initialize;
    void initialize(int a_priority = 50) override;
    void step(float dt) override;

    std::string get_system_name() override {
        return "StartScreenSystem";
    }

    void handle_mouse_move(double x, double y);
    void handle_mouse_click(int btn, int action, int mods);
};
