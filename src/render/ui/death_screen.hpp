#pragma once
#include "base_screen.hpp"

class DeathScreen : public BaseScreen {
public:
    DeathScreen();
    ~DeathScreen() override = default;

    void show();
    void hide();

    void set_on_title(std::function<void()> cb) {
        on_title = std::move(cb);
    }

    void draw();
    void handle_key(int key, int action);

    bool is_active() const override {
        return visible;
    }

protected:
    void on_button_click(const std::string& label) override;

private:
    bool visible = false;
    std::function<void()> on_title;

    const float PANEL_NX = 0.50f;
    const float PANEL_NY = 0.82f;
    const float PANEL_NW = 0.36f;
    const float PANEL_NH = 0.22f;

    const float TITLE_NY = 0.88f;
    const float SUBTITLE_NY = 0.84f;
    const float HINT_NY = 0.79f;

    int death_message_idx = 0;
    std::vector<std::string> death_messages;
};
