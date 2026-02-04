#pragma once

#include "game_system.hpp"

/**
 * System responsible for handling inputs that control the player.
 */
class ProximitySystem final : public GameSystem<ProximitySystem> {
    static constexpr float PROXIMITY_THRESHOLD = 5.f;

protected:
    Logger logger;

public:
    void step(float dt) override;
    std::string get_system_name() override;
};
