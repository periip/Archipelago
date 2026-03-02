#pragma once

#include "game_system.hpp"

class FootstepSystem final : public GameSystem<FootstepSystem> {
    friend class Singleton<FootstepSystem>;

public:
    void step(float dt) override;
    std::string get_system_name() override;
};
