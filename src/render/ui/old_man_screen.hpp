#pragma once
#include <string>
#include <vector>

#include "base_screen.hpp"

class OldManScreen : public BaseScreen {
public:
    Entity old_man;
    OldManScreen();
    void show();
    void hide();

    bool is_active() const override {
        return active;
    }

    void draw();
    void handle_key(int key, int, int action, int);

protected:
    void on_button_click(const std::string& label) override;

private:
    void next_line();
    bool active = false;
    int line_idx = 0;
    std::vector<std::string> lines;

    std::unordered_set<int> used_indices;
};
