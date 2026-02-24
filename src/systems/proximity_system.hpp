#pragma once

#include "game_system.hpp"

/**
 * System responsible for determining entities within a nearness threshold to
 * the player
 */
class ProximitySystem final : public GameSystem<ProximitySystem> {
public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
