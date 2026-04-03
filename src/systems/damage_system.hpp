#pragma once

#include "game_system.hpp"

/**
 * System responsible for determining when to deal damage on collisions
 */
class DamageSystem final : public GameSystem<DamageSystem> {
public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
    void hurt(const Entity& entity, int damage, const Entity* attacker = nullptr);
    void drop_loot_and_cleanup(const Entity& entity, const glm::vec2& position);
};
