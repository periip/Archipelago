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

    int death_message_idx = 0;
    std::vector<std::string> death_messages;
};
