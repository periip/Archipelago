#pragma once

#include <array>

#include "game_system.hpp"
#include "core/ecs/components.hpp"
#include "render/texture.hpp"

/**
 * System responsible for generating various demos for milestones
 */
class DemoSystem final : public GameSystem<DemoSystem> {
protected:
    Logger logger;

    /**
     * @brief Spawns any entities used in this demo.
     */
    void spawn();

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;

    void init_collision_stationary(Entity e, Motion& m, Texture& t, CollisionFilter& cf);
};
