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
    void handle_key(int key, int, int action, int);

protected:
    void on_button_click(const std::string& label) override;

private:
    void next_line();
    bool active = false;
    bool loop;
    int line_idx = 0;
    int dialogue_idx = 0;
    std::vector<std::vector<std::string>> lines;
    std::vector<std::string> mumble_lines;
    std::vector<std::string> ending_lines = {"Congratulations, you've completed my puzzles...",
                                             "Now, get your reward.."};
    double last_sound_time = -999.0;
};
