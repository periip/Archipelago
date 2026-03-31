#pragma once
#include "base_screen.hpp"
#include "controls_screen.hpp"

class PauseScreen : public BaseScreen {
public:
    PauseScreen();
    void update(float dt);
    void draw();
    void show();
    void hide();
    bool is_active() const override;

protected:
    void on_button_click(const std::string& label) override;

private:
    bool visible = false;
    bool pending_show_controls = false;

    ControlsScreen controls_screen;

    float offset_x = 0.f;
    float target_offset_x = 0.f;
};
