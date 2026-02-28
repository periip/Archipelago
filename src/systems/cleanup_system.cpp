#include "cleanup_system.hpp"

#include "core/ecs/registry.hpp"

void CleanupSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);
}

void CleanupSystem::step(float /*dt*/) {
    for (auto& entity : to_remove) {
        registry.remove_all_components_of(entity);
    }
}

std::string CleanupSystem::get_system_name() {
    return "CleanupSystem";
}
