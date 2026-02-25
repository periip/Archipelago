#include "creatures_system.hpp"
#include "render/sprite_handler.hpp"

void CreatureSystem::spawn_system(float elapsed_ms) {
    spawn_countdown -= elapsed_ms;
    if (spawn_countdown > 0.0f) {
        return;
    }

    spawn_countdown = SPAWN_COOLDOWN;
    const auto type = static_cast<CreatureType>(Randomizer::get_random_int(0, static_cast<int>(CreatureType::MAX_CREATURES) - 1));

    spawn_creature_of_type(type);
}

// TODO: refactor this to be more data driven and less hardcoded, maybe with a spawn table or something
void CreatureSystem::spawn_creature_of_type(CreatureType type) {
    const CreatureDefinition& def = creature_definitions[type];
    logger.info("Spawning: " + std::string(def.name));

    auto entity = Entity();
    Creature& creature = registry.creatures.emplace(entity);

    creature.type = type;
    
    registry.healths.emplace(entity, Health{def.health});

    creature.speed = static_cast<float>(def.speed);
    creature.state = CreatureState::WANDERING;
    creature.wander_cooldown = WANDER_COOLDOWN;


    const vec2 spawn_point = Map::get_instance()->get_random_valid_position();
    auto& motion = registry.motions.emplace(entity);
    auto& transform = registry.transforms.emplace(entity);

    creature.target_position = spawn_point;

    transform.rotation = 0.f;
    motion.velocity = {0.f, 0.f};
    transform.position = spawn_point;
    logger.info("At: (" + std::to_string(spawn_point.x) + ", " + std::to_string(spawn_point.y) + ")");

    registry.sprites.emplace(entity, SpriteHandler::create_sprite(std::string(def.name), LayerType::OBJECTS));
    registry.aabbs.emplace(entity);

    // Only hostile/neutral creatures register as deadly
    if (def.behavior != CreatureBehavior::PASSIVE) {
        registry.deadlys.insert(entity, {def.health});
    }
}
