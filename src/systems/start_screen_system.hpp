#pragma once
#include "render/ui/base_screen.hpp"
#include "systems/game_system.hpp"

class StartScreenSystem : public GameSystem<StartScreenSystem>, public BaseScreen {
    friend class Singleton<StartScreenSystem>;
    StartScreenSystem() = default;
    ~StartScreenSystem() override = default;

    bool is_active() const override;
    void on_button_click(const std::string& label) override;

    bool m_was_active = false;  // track state transitions

public:
    using GameSystem<StartScreenSystem>::initialize;
    void initialize(int a_priority) override;
    void step(float dt) override;

    std::string get_system_name() override {
        return "StartScreenSystem";
    }
};
