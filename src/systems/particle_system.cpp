#include "particle_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"

void ParticleSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority, LoggerCategory::Render);
}

void ParticleSystem::step(float dt) {
    timer -= dt;
    if (timer < 0) {
        timer = SPAWN_RATE;

        create_leaf_particle();
    }

    registry.particles.for_each([&](const Entity& entity, Particle& particle) {
        particle.life -= dt;

        if (particle.life <= 0.f) {
            registry.remove_all_components_of(entity);
            return;
        }

        particle.color.a -= dt * 2.5f;
    });
}

void ParticleSystem::create_leaf_particle() {
    auto particle_entity = Entity();
    // registry.transforms.emplace(particle_entity, particle_entity, g_player.entity(), vec2(0.f, 10.f), 0.f, vec2(0.5),
    // g_player.transform());
    registry.transforms.emplace(particle_entity, g_player.transform().position);
    registry.motions.emplace(particle_entity, vec2(0, 20));

    Sprite sprite = SpriteHandler::create_sprite("effects/leaves", LayerType::EFFECTS);
    SpriteHandler::set_channel_of_sprite(sprite, 0, Randomizer::get_instance()->get_random_int(0, 4));
    registry.sprites.insert(particle_entity, sprite);
    registry.particles.emplace(particle_entity, vec4(1.f), 500.f);
}

std::string ParticleSystem::get_system_name() {
    return "ParticleSystem";
}
