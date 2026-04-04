#include "creatures_system.hpp"

void CreatureSystem::initialize(int a_priority) {  // NOLINT
    GameSystem::initialize(a_priority);
    pre_spawn_creatures();
}

float CreatureSystem::get_pathfind_timer() {
    return pathfind_timer;
}

void CreatureSystem::add_pathfind_timer(float dt) {
    pathfind_timer += dt;
}

void CreatureSystem::reset_pathfind_timer() {
    pathfind_timer = 0.f;
}

void CreatureSystem::step(const float dt) {
    reset_pathfind_timer();
    spawn_system(dt);
    // Update the AI of all creatures
    ai_system(dt);
    attack_player_system(dt);

    // Update the animation state of all creatures
    animation_system();
}

std::string CreatureSystem::get_system_name() {
    return "CreatureSystem";
}
