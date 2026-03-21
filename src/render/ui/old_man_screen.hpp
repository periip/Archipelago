#pragma once
#include <string>
#include <vector>

#include "base_screen.hpp"

class OldManScreen : public BaseScreen {
public:
    OldManScreen();
    void show();
    void hide();

    bool is_active() const override {
        return active;
    }

    void draw();
    void handle_key(int key, int action);

protected:
    void on_button_click(const std::string& label) override;

private:
    bool active = false;
    int line_idx = 0;
    std::vector<std::string> lines;
};
