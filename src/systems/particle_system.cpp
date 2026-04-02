#include "particle_system.hpp"

#include <glm/gtx/rotate_vector.hpp>

#include "cleanup_system.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "tween/keyframes.hpp"

void ParticleSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority, LoggerCategory::Render);
}

void ParticleSystem::step(float dt) {
    registry.particle_generator_groups.for_each([&](const Entity& entity, ParticleGeneratorGroup& group) {
        for (int i = static_cast<int>(group.generators.size()) - 1; i >= 0; i--) {
            const auto remove_generator = [&]() {
                group.generators.erase(group.generators.begin() + i);
                generators_loaded[entity].erase(generators_loaded[entity].begin() + i);
                if (group.generators.size() == 0) {
                    registry.particle_generator_groups.remove(entity);  // only remove particle generator group if empty
                    generators_loaded.erase(entity);
                }
            };

            ParticleGenerator& generator = group.generators[i];
            load_generator(entity, generator, i);
            if (!generator.is_active || generators_loaded[entity][i] != LoadStatus::READY) {
                continue;
            }

            generator.timer -= dt;
            bool removed = false;
            while (generator.timer <= 0.f) {  // to factor in missed cycles from big dt
                const auto& def = particle_definitions.at(generator.type);
                create_particles(registry.transforms.get(entity).position, def, generator.spawn_params);

                generator.timer += generator.spawn_rate + Randomizer::get_random_float(0.f, def.spawn_time_range);

                if (def.generator_type == "burst") {
                    // Burst emitters should only fire once
                    removed = true;
                    remove_generator();
                    break;
                }
            }

            if (removed) {
                continue;
            }

            if (generator.lifetime > 0.f) {
                generator.lifetime -= dt;
                if (generator.lifetime <= 0.f) {
                    remove_generator();
                    continue;
                }
            }
        }
    });

    registry.particles.for_each([&](const Entity& entity, Particle& particle) {
        particle.life -= dt;
        if (particle.life <= 0.f) {
            CleanupSystem::to_remove.insert(entity);
            return;
        }

        if (particle.end_tween.type == "shrink") {
            if (particle.life <= particle.end_tween.duration && !registry.tweens.has(entity)) {
                // Let tween delete the particle to avoid particle appearing again
                registry.tweens.emplace(entity, true, TweenKeyframes::shrink_to_zero(particle.end_tween.duration));
            }

            // Apply deceleration (proportional to duration) to particles during shrink tween
            if (particle.life <= particle.end_tween.duration) {
                auto& motion = registry.motions.get(entity);
                const float shrink_progress = particle.life / particle.end_tween.duration;
                motion.velocity *= shrink_progress;
            }
        }

        if (particle.end_tween.type == "fade") {
            if (particle.life <= particle.end_tween.duration && !registry.tweens.has(entity)) {
                registry.tweens.emplace(entity, true, TweenKeyframes::fade_out(particle.end_tween.duration));
            }
        }
    });
}

void ParticleSystem::load_generator(const Entity& entity, ParticleGenerator& generator, int index) {
    // Intialize statuses as PENDING
    while (static_cast<size_t>(index) >= generators_loaded[entity].size()) {
        generators_loaded[entity].push_back(LoadStatus::PENDING);
    }

    const LoadStatus status = generators_loaded[entity][index];

    if (status != LoadStatus::PENDING) {
        return;
    }

    const auto def_it = particle_definitions.find(generator.type);
    if (def_it == particle_definitions.end()) {
        logger.error("Missing particle definition for '%s' on entity %d", generator.type.c_str(), entity.id());
        generators_loaded[entity][index] = LoadStatus::MISSING;
        return;
    }

    const ParticleDefinition& def = def_it->second;

    if (def.particles_per_second <= 0 || def.lifetime <= 0.f || def.generator_lifetime < 0.f ||
        (def.end_tween.type != "" && def.end_tween.duration <= 0.f)) {
        logger.error("Invalid particle definition for '%s' on entity %d", generator.type.c_str(), entity.id());
        generators_loaded[entity][index] = LoadStatus::INVALID;
        return;
    }

    const float def_spawn_rate = 1000.f / static_cast<float>(def.particles_per_second);
    // Checks if there's a defined spawn rate
    if (abs(generator.spawn_rate - def_spawn_rate) > 1e-3f) {
        generator.spawn_rate = def_spawn_rate;
        generator.timer = generator.spawn_rate;
    }

    if (def.generator_type == "burst") {
        // Burst emitters should fire immediately once, then get removed
        generator.timer = 0.f;
    }

    generator.lifetime = def.generator_lifetime;
    generators_loaded[entity][index] = LoadStatus::READY;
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
    vec2 direction = params.direction.value_or(def.direction);
    if (length2(direction) < 1e-6f) {
        direction = vec2(0.f, -1.f);
    } else {
        direction = normalize(direction);
    }

    // Rotate the direction vector by the direction jitter angle
    const float direction_jitter = radians(Randomizer::get_random_float(-def.direction_range, def.direction_range));
    const float cos_angle = cos(direction_jitter);
    const float sin_angle = sin(direction_jitter);
    direction =
        vec2(direction.x * cos_angle - direction.y * sin_angle, direction.x * sin_angle + direction.y * cos_angle);

    // Calculate forward/back offset in the direction vector
    const float offset_forward_range = params.offset_forward_range.value_or(0.f);
    const float offset_forward =
        params.offset_forward.value_or(0.f) + Randomizer::get_random_float(-offset_forward_range, offset_forward_range);

    // Calculate lateral offset (perpendicular to direction, left/right)
    const vec2 perpendicular = vec2(-direction.y, direction.x);  // 90-degree counter-clockwise rotation
    const float offset_lateral_range = params.offset_lateral_range.value_or(0.f);
    const float offset_lateral =
        params.offset_lateral.value_or(0.f) + Randomizer::get_random_float(-offset_lateral_range, offset_lateral_range);

    // Calculate final spawn position
    const vec2 spawn_pos = start_pos + params.spawn_offset.value_or(def.spawn_offset) + direction * offset_forward +
                           perpendicular * offset_lateral + jitter;

    // Calculate angle
    const float angle = Randomizer::get_random_float(0, def.angular_start_range);

    registry.transforms.emplace(particle_entity, spawn_pos, angle, vec2(def.scale));
    registry.motions.emplace(particle_entity, direction * speed, 0, def.acceleration);

    // TODO(Perry)(nice to have):  Need better design for particle variants
    const Sprite sprite = SpriteHandler::create_sprite("effects/" + def.type, LayerType::EFFECTS);
    // int channel = Randomizer::get_random_int(0, def.variants.channel_range);
    // int frame = Randomizer::get_random_int(0, def.variants.frame_range);
    // SpriteHandler::set_channel_of_sprite(sprite, channel, frame);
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
