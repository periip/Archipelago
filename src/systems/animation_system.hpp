#pragma once

#include <vector>

#include "core/ecs/entity.hpp"
#include "game_system.hpp"

/**
 * System responsible for determining entities within a nearness threshold to
 * the player
 */
class AnimationSystem final : public GameSystem<AnimationSystem> {
    std::vector<Entity> clear_list;

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
