#pragma once
#include "base_screen.hpp"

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

    float offset_x = 0.f;
    float target_offset_x = 0.f;
    const float SLIDE_SPEED = 8.f;

    const float PANEL_NX = 0.18f;
    const float PANEL_NY = 0.50f;
    const float PANEL_NW = 0.28f;
    const float PANEL_NH = 0.70f;
};
