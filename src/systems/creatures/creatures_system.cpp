#include "creatures_system.hpp"

Logger CreatureSystem::logger("Creature System", LoggerCategory::System);

void CreatureSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);
}

void CreatureSystem::step(const float dt) {
    ai_system(dt);
    attack_system();
    spawn_system(dt);
}

std::string CreatureSystem::get_system_name() {
    return "CreatureSystem";
}
