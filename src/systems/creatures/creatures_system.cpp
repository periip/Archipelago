#include "creatures_system.hpp"

void CreatureSystem::initialize(int a_priority) {  // NOLINT
    GameSystem::initialize(a_priority);
}

void CreatureSystem::step(const float dt) {
    // Update the AI of all creatures
    ai_system(dt);

    attack_player_system(dt);

    // Update the animation state of all creatures
    animation_system();
    spawn_system(dt);
}

std::string CreatureSystem::get_system_name() {
    return "CreatureSystem";
}
