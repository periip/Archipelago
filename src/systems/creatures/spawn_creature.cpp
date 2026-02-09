#include "creatures_system.hpp"
static Logger logger;
Logger Creature_Systems::logger("Creature System: Spawn",
                                LoggerCategory::System);

void Creature_Systems::spawn_creatures(float elapsed_ms) {
    spawn_countDown -= elapsed_ms;

    if (spawn_countDown <= 0.0f) {
        logger.info("Spawned creature");
        spawn_countDown = SPAWN_COOLDOWN;

        auto entity = Entity();

        Creature &creature = registry.creatures.emplace(entity);

        vec2 spawn_point = Map::get_instance()->get_random_valid_position();

        auto &motion = registry.motions.emplace(entity);
        motion.angle = 0.f;
        motion.velocity = {0, 0};
        logger.info("Spawning at: (" + std::to_string(spawn_point.x) + ", " +
                    std::to_string(spawn_point.y) + ")");
        motion.position = spawn_point;

        // all of these are place holder values, in M2 will hvae multiple
        // creatures, will need to make a libaray of them
        creature.health = 10;
        creature.speed = 4.0f;
        creature.damage = 5;

        creature.detectionRadius = 24.0f;
        creature.attackRadius = 3.0f;
        creature.wanderCooldown = 10.0f;

        creature.state = Creature_State::WANDERING;

        registry.textures.emplace(
            entity, RenderSystem::get_instance()->query_texture("floater_3"));
        registry.aabbs.emplace(entity);

        registry.deadlys.emplace(entity);
    }
}
