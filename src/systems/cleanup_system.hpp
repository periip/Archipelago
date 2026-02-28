#pragma once

#include <unordered_set>

#include "core/common.hpp"
#include "core/ecs/entity.hpp"
#include "systems/game_system.hpp"

/**
 * @brief System used to clean up all entities that must be removed this frame.
 */
class CleanupSystem final : public GameSystem<CleanupSystem> {
public:
    static std::unordered_set<Entity> to_remove;
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
