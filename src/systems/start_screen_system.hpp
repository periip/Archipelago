#pragma once
#include "render/ui/base_screen.hpp"
#include "systems/game_system.hpp"

class StartScreenSystem : public GameSystem<StartScreenSystem>, public BaseScreen {
    friend class Singleton<StartScreenSystem>;
    StartScreenSystem() = default;
    ~StartScreenSystem() override = default;

    bool is_active() const override;
    void on_button_click(const std::string& label) override;

public:
    using GameSystem<StartScreenSystem>::initialize;
    void initialize(int a_priority = 50) override;
    void step(float dt) override;

    std::string get_system_name() override {
        return "StartScreenSystem";
    }

    const float CENTER_X = 0.50f;
    const float BTN_TOP_Y = 0.55f;
    const float BTN_SPACING = 0.115f;
    const float BTN_W = 0.24f;
    const float BTN_H = 0.08f;

    const std::string TITLE = "ARCHIPELAGO";
    const std::string FONT_TITLE = "MedievalSharp-Regular";
    const std::string FONT_BUTTON = "SourceSansPro-Regular";
    const float TS = 2.0f;

    const float PAD_X = 0.04f;
    const float PAD_Y = 0.07f;
};
