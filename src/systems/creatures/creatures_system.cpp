#include "creatures_system.hpp"

Logger CreatureSystem::logger("Creature System", LoggerCategory::System);

void CreatureSystem::initialize() {
    logger.info("Initializing");
    spawn_countdown = SPAWN_COOLDOWN;
}

void CreatureSystem::step(float elapsed_ms) {
    ai_system(elapsed_ms);
    //movement_system(elapsed_ms);
    attack_system();
    spawn_system(elapsed_ms);
}
