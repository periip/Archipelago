#include "core/sound_engine.hpp"
#include "creatures_system.hpp"
#include "render/anchors.hpp"
#include "render/sprite_handler.hpp"

static std::unordered_map<CreatureType, int> spawn_counts;

static const std::unordered_map<CreatureType, int> SPAWN_QUOTA = {
    {CreatureType::BUNNY,    4},
    {CreatureType::COW,      3},
    {CreatureType::CHICKEN,  3},
    {CreatureType::GOOSE,    1},
    {CreatureType::WOLF,     1},
    {CreatureType::SLIME,    3},
    {CreatureType::SKELETON, 3},
    {CreatureType::MIMIC,    2},
};


void CreatureSystem::spawn_system(float elapsed_ms) {
    spawn_countdown -= elapsed_ms;
    if (spawn_countdown > 0.f) return;
    spawn_countdown = SPAWN_COOLDOWN;

    for (const auto& [type, quota] : SPAWN_QUOTA) {
        int current = spawn_counts[type];
        if (current < quota) {
            spawn_creature_of_type(type);
            spawn_counts[type]++;
        }
    }
}

void CreatureSystem::spawn_creature_of_type(CreatureType type) {
    const CreatureDefinition& def = creature_definitions[type];
    logger.info("Spawning: " + std::string(def.name));

    auto entity = Entity();
    Creature& creature = registry.creatures.emplace(entity);

    creature.type = type;
    creature.speed = static_cast<float>(def.speed);
    creature.detection_radius = def.detection_radius;
    creature.attack_radius = def.attack_radius;
    creature.state = CreatureState::WANDERING;
    creature.wander_cooldown = WANDER_COOLDOWN;
    creature.ani_state = AnimationState::IDLE;

    const vec2 spawn_point = Map::get_instance()->get_random_valid_position();

    auto& transform = registry.transforms.emplace(entity, spawn_point, 0.f);
    auto& motion = registry.motions.emplace(entity);
    registry.healths.emplace(entity, Health{def.health});

    logger.info("Spawning at: (%s)", glm::to_string(spawn_point));

    // Minimalistic health bar
    auto health_bar_entity = Entity();
    registry.transforms.emplace(health_bar_entity, health_bar_entity, entity, vec2(0.f, 0.5f), 0.f, vec2(0.25f * 0.25f),
                                transform);
    registry.sprites.insert(health_bar_entity,
                            SpriteHandler::create_sprite("rectangle", LayerType::OBJECTS_HUD, Anchors::BOTTOM));


    transform.rotation = 0.f;
    motion.velocity = {0.f, 0.f};
    transform.position = spawn_point;

    registry.sprites.emplace(entity, SpriteHandler::create_sprite(std::string(def.texture_root), LayerType::OBJECTS));
    registry.aabbs.emplace(entity);


    // Only hostile/neutral creatures register as deadly
    if (def.behavior != CreatureBehavior::PASSIVE) {
       
        registry.deadlys.emplace(entity, Deadly{def.damage});

       
        // Creatures have one hp
        registry.healths.insert(entity, {1});

    }
}
