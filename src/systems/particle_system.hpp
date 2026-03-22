#pragma once
#include <utility>

#include "core/config.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "core/ecs/particle_definitions.hpp"
#include "core/utilities.hpp"
#include "render/common.hpp"
#include "systems/game_system.hpp"

enum class LoadStatus { PENDING, READY, MISSING, INVALID };

/**
 * @brief Particle system which manages particle entities.
 */
class ParticleSystem : public GameSystem<ParticleSystem> {
    friend class Singleton<ParticleSystem>;
    std::unordered_map<Entity, std::vector<LoadStatus>> generators_loaded;

    /**
     * @brief Create a particle entity with the respective particle definition
     */
    void create_particles(vec2 start_pos, const ParticleDefinition& def, const ParticleSpawnParams& params);

    void create_stream_particle(vec2 start_pos, const ParticleDefinition& def, const ParticleSpawnParams& params);

    void create_burst_particle(vec2 start_pos, const ParticleDefinition& def, const ParticleSpawnParams& params);

    /**
     * @brief Loads particle generator from particle definition
     */
    void load_generator(const Entity& entity, ParticleGenerator& generator, int index);

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
