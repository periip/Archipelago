#include "particle_system.hpp"

#include <glm/gtx/rotate_vector.hpp>

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "tween/keyframes.hpp"

void ParticleSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority, LoggerCategory::Render);
}

void ParticleSystem::step(float dt) {
    registry.particle_generators.for_each([&](const Entity& entity, ParticleGenerator& generator) {
        const auto remove_generator = [&]() {
            registry.particle_generators.remove(entity);  // only remove generator, not entire entity
            generator_loaded.erase(entity);
        };

        if (!generator.is_active) {
            return;
        }

        load_generator(entity, generator);
        if (generator_loaded[entity] != LoadStatus::READY) {
            return;
        }

        const ParticleDefinition& def = particle_definitions.at(generator.type);

        generator.timer -= dt;
        if (generator.timer <= 0.f) {
            create_particles(registry.transforms.get(entity).position, def, generator.spawn_params);

            if (def.generator_type == "burst") {
                remove_generator();
                return;
            }

            // might drop spawns on longer frames
            generator.timer = generator.spawn_rate;
        }

        // placed after create_particles for at least one spawn on expiration
        if (def.generator_lifetime > 0.f) {
            generator.lifetime -= dt;
            if (generator.lifetime <= 0.f) {
                remove_generator();
                return;
            }
        }
    });

    registry.particles.for_each([&](const Entity& entity, Particle& particle) {
        particle.life -= dt;
        if (particle.life <= 0.f) {
            registry.remove_all_components_of(entity);
            return;
        }

        if (particle.end_tween.type == "shrink") {
            if (particle.life <= particle.end_tween.duration && !registry.tweens.has(entity)) {
                // Let tween delete the particle to avoid particle appearing again
                registry.tweens.emplace(entity, true, TweenKeyframes::shrink_to_zero(particle.end_tween.duration));
            }

            // Apply deceleration (proportional to duration) to particles during shrink phase
            if (particle.life <= particle.end_tween.duration) {
                auto& motion = registry.motions.get(entity);
                const float shrink_progress = particle.life / particle.end_tween.duration;
                motion.velocity *= shrink_progress;
            }
        }
    });
}

void ParticleSystem::load_generator(const Entity& entity, ParticleGenerator& generator) {
    const auto status_it = generator_loaded.find(entity);
    const LoadStatus status = status_it == generator_loaded.end() ? LoadStatus::PENDING : status_it->second;

    if (status != LoadStatus::PENDING) {
        return;
    }

    const auto def_it = particle_definitions.find(generator.type);
    if (def_it == particle_definitions.end()) {
        logger.error("Missing particle definition for '%s' on entity %d", generator.type.c_str(), entity.id());
        generator_loaded[entity] = LoadStatus::MISSING;
        return;
    }

    const ParticleDefinition& def = def_it->second;

    if (def.particles_per_second <= 0 || def.lifetime <= 0.f || def.generator_lifetime < 0.f ||
        (def.end_tween.type != "" && def.end_tween.duration <= 0.f)) {
        logger.error("Invalid particle definition for '%s' on entity %d", generator.type.c_str(), entity.id());
        generator_loaded[entity] = LoadStatus::INVALID;
        return;
    }

    const float def_spawn_rate = 1000.f / static_cast<float>(def.particles_per_second);
    // Checks if there's a defined spawn rate
    if (abs(generator.spawn_rate - def_spawn_rate) > 1e-3f) {
        generator.spawn_rate = def_spawn_rate;
        generator.timer = generator.spawn_rate;
    }

    if (def.generator_type == "burst") {
        // Burst emitters should fire immediately once, then get removed.
        generator.timer = 0.f;
    }

    generator.lifetime = def.generator_lifetime;
    generator_loaded[entity] = LoadStatus::READY;
}

void ParticleSystem::create_particles(vec2 start_pos, const ParticleDefinition& def,
                                      const ParticleSpawnParams& params) {
    if (def.generator_type == "stream") {
        create_stream_particle(start_pos, def, params);
    } else if (def.generator_type == "burst") {
        create_burst_particle(start_pos, def, params);
    } else {
        logger.error("Invalid generator type '%s' for particle type '%s'", def.generator_type.c_str(),
                     def.type.c_str());
    }
}

void ParticleSystem::create_stream_particle(vec2 start_pos, const ParticleDefinition& def,
                                            const ParticleSpawnParams& params) {
    const auto particle_entity = Entity();

    // Calculate spawn position
    const vec2 jitter = {Randomizer::get_random_float(-def.spawn_offset_range.x, def.spawn_offset_range.x),
                         Randomizer::get_random_float(-def.spawn_offset_range.y, def.spawn_offset_range.y)};

    // Calculate speed
    const float base_speed = def.speed + Randomizer::get_random_float(-def.speed_range, def.speed_range);
    const float speed = base_speed < 0.f ? 0.f : base_speed;

    // Calculate direction
    vec2 direction = params.is_set ? params.direction : def.direction;
    if (length2(direction) < 1e-6f) {
        direction = vec2(0.f, -1.f);
    } else {
        direction = normalize(direction);
    }

    const float direction_jitter = radians(Randomizer::get_random_float(-def.direction_range, def.direction_range));
    const float cos_angle = cos(direction_jitter);
    const float sin_angle = sin(direction_jitter);
    // Rotate the direction vector by the direction jitter angle
    direction =
        vec2(direction.x * cos_angle - direction.y * sin_angle, direction.x * sin_angle + direction.y * cos_angle);

    const float offset_forward =
        params.is_set ? Randomizer::get_random_float(-params.offset_forward_range, params.offset_forward_range) : 0.f;
    const vec2 spawn_pos = start_pos + def.spawn_offset + direction * offset_forward + jitter;

    registry.transforms.emplace(particle_entity, spawn_pos);
    registry.motions.emplace(particle_entity, direction * speed);

    const Sprite sprite = SpriteHandler::create_sprite("effects/" + def.type, LayerType::EFFECTS);
    registry.sprites.insert(particle_entity, sprite);

    registry.particles.emplace(particle_entity, vec4(1.f), def.lifetime, def.end_tween);
}

void ParticleSystem::create_burst_particle(vec2 start_pos, const ParticleDefinition& def,
                                           const ParticleSpawnParams& params) {
    const int total_particles = def.particles_per_second;
    for (int i = 0; i < total_particles; ++i) {
        create_stream_particle(start_pos, def, params);
    }
}

std::string ParticleSystem::get_system_name() {
    return "ParticleSystem";
}
