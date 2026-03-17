#pragma once
#include <utility>

#include "core/config.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "core/utilities.hpp"
#include "render/common.hpp"
#include "systems/game_system.hpp"

/**
 * @brief Particle system which manages particle entities.
 */
class ParticleSystem : public GameSystem<ParticleSystem> {
    friend class Singleton<ParticleSystem>;

    void create_leaf_particle();
    const float SPAWN_RATE = 100.f;
    float timer = SPAWN_RATE;

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
