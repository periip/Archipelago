#pragma once

#include "game_system.hpp"

/**
 * System responsible for determining entities within a nearness threshold to
 * the player
 */
class ProximitySystem final : public GameSystem<ProximitySystem> {
    // The configurable detection threshold
    static constexpr float PROXIMITY_THRESHOLD = 40.f;

    void on_key(int key, int, int action, int);

protected:
    Logger logger;

public:
    void initialize(int a_priority);
    void step(float dt) override;
    std::string get_system_name() override;
};
