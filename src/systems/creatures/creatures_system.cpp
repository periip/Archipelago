#include "creatures_system.hpp"

Logger CreatureSystem::logger("Creature System", LoggerCategory::System);

void CreatureSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void CreatureSystem::step(float elapsed_ms) {
    ai_system(elapsed_ms);
    attack_system();
    spawn_system(elapsed_ms);
}

std::string CreatureSystem::get_system_name() {
    return "CreatureSystem";
}