#include "creatures_system.hpp"

namespace {
static Logger logger;
}  // namespace

Logger Creature_Systems::logger("Creature System: Spawn", LoggerCategory::System);

void Creature_Systems::spawn_creatures(float elapsed_ms) {
    spawn_countdown -= elapsed_ms;

    if (spawn_countdown <= 0.0f) {
        logger.info("Spawned creature");
        spawn_countdown = SPAWN_COOLDOWN;

        auto entity = Entity();

        Creature& creature = registry.creatures.emplace(entity);

        const vec2 spawn_point = Map::get_instance()->get_random_valid_position();

        auto& motion = registry.motions.emplace(entity);
        motion.angle = 0.f;
        motion.velocity = {0, 0};
        logger.info("Spawning at: (" + std::to_string(spawn_point.x) + ", " + std::to_string(spawn_point.y) + ")");
        motion.position = spawn_point;

        // all of these are placeholder values, in M2 will hvae multiple
        // creatures, will need to make a libaray of them
        creature.speed = 4.0f;

        creature.detection_radius = 24.0f;
        creature.attack_radius = 3.0f;
        creature.wander_cooldown = 10.0f;

        creature.state = CreatureState::WANDERING;

        registry.textures.emplace(entity, RenderSystem::get_instance()->query_texture("floater_3"));
        auto& creature_aabb = registry.aabbs.emplace(entity);
        creature_aabb.category = CollisionCallback::Category::ENEMY;

        // Creatures deal one damage on impact
        registry.deadlys.insert(entity, {1});

        // Creatures have one hp
        registry.healths.insert(entity, {1});
    }
}
