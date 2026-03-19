#include "particle_system.hpp"

#include <glm/gtx/rotate_vector.hpp>

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"

void ParticleSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority, LoggerCategory::Render);
}

void ParticleSystem::step(float dt) {
    registry.particle_generators.for_each([&](const Entity& entity, ParticleGenerator& generator) {
        const auto def_it = particle_definitions.find(generator.type);
        if (def_it == particle_definitions.end()) {
            logger.error("Missing particle definition for '%s' on entity %d", generator.type.c_str(), entity.id());
            return;
        }

        const ParticleDefinition& def = def_it->second;
        if (def.particles_per_second <= 0) {
            return;
        }

        const float def_spawn_rate = 1000.f / static_cast<float>(def.particles_per_second);
        // Checks if there's a definition spawn rate
        if (abs(generator.spawn_rate - def_spawn_rate) > 1e-3f) {
            generator.spawn_rate = def_spawn_rate;
            generator.timer = generator.spawn_rate;
        }

        generator.timer -= dt;
        if (generator.timer <= 0.f) {
            generator.timer += generator.spawn_rate;
            create_particle(registry.transforms.get(entity).position, def);
        }
    });

    registry.particles.for_each([&](const Entity& entity, Particle& particle) {
        particle.life -= dt;
        if (particle.life <= 0.f) {
            registry.remove_all_components_of(entity);
            return;
        }
    });
}

void ParticleSystem::create_particle(vec2 start_pos, const ParticleDefinition& def) {
    const auto particle_entity = Entity();

    // Calculate spawn position
    const vec2 jitter = {Randomizer::get_random_float(-def.spawn_offset_range.x, def.spawn_offset_range.x),
                         Randomizer::get_random_float(-def.spawn_offset_range.y, def.spawn_offset_range.y)};
    const vec2 spawn_pos = start_pos + def.spawn_offset + jitter;

    // Calculate speed
    const float base_speed = def.speed + Randomizer::get_random_float(-def.speed_range, def.speed_range);
    const float speed = base_speed < 0.f ? 0.f : base_speed;

    // Calculate direction
    vec2 direction = def.direction;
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

    registry.transforms.emplace(particle_entity, spawn_pos);
    registry.motions.emplace(particle_entity, direction * speed);

    const Sprite sprite = SpriteHandler::create_sprite("effects/" + def.type, LayerType::EFFECTS);
    registry.sprites.insert(particle_entity, sprite);
    registry.particles.emplace(particle_entity, vec4(1.f), def.life_time);
}

std::string ParticleSystem::get_system_name() {
    return "ParticleSystem";
}
