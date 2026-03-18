#pragma once
#include <utility>

#include "core/config.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "core/ecs/particle_definitions.hpp"
#include "core/utilities.hpp"
#include "render/common.hpp"
#include "systems/game_system.hpp"

/**
 * @brief Particle system which manages particle entities.
 */
class ParticleSystem : public GameSystem<ParticleSystem> {
    friend class Singleton<ParticleSystem>;

    /**
     * @brief Create a particle entity with the respective particle definition
     */
    void create_particle(vec2 start_pos, const ParticleDefinition& def);

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
