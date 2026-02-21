#pragma once

#include "game_system.hpp"

/**
 * System responsible for determining when to deal damage on collisions
 */
class DamageSystem final : public GameSystem<DamageSystem> {
protected:
    Logger logger;

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
