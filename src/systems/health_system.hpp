#pragma once

#include "game_system.hpp"

/**
 * System responsible for determining how to handle entities with Health
 */
class HealthSystem final : public GameSystem<HealthSystem> {
protected:
    Logger logger;

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
