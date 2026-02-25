#pragma once

#include "game_system.hpp"

/**
 * System responsible for determining entities within a nearness threshold to
 * the player
 */
class NearestInteractableSystem final : public GameSystem<NearestInteractableSystem> {
    void clear_all_nearest();

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
