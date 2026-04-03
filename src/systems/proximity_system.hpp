#pragma once

#include <glm/vec2.hpp>

#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "game_system.hpp"

using glm::vec2;

/**
 * System responsible for determining entities within a nearness threshold to
 * the player
 */
class ProximitySystem final : public GameSystem<ProximitySystem> {
    void update_nearest(const Entity& nearest_entity, const vec2& nearest_item_world_position);
    void outline_nearest(const Entity& entity, const Outline outline);

public:
    void clear_all_nearest();
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
