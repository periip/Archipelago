#include "cleanup_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/player.hpp"

std::unordered_set<Entity> CleanupSystem::to_remove{};

void CleanupSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);
}

void CleanupSystem::step(float /*dt*/) {
    for (auto& entity : to_remove) {
        if (entity == g_player.entity()) {
            logger.fatal("The player was deleted.");
            continue;
        }
        registry.remove_all_components_of(entity);
    }
    to_remove.clear();
}

std::string CleanupSystem::get_system_name() {
    return "CleanupSystem";
}
