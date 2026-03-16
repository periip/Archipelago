#include "loot_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/logger.hpp"

void LootSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);
    logger = Logger("LootSystem", LoggerCategory::System);
}

void LootSystem::step(float /*dt*/) {
    registry.loot_tables.for_each([&](const Entity& entity, const LootTable& loot) {
        if (!registry.interacteds.has(entity)) {
            return;
        }
    });
}

std::string LootSystem::get_system_name() {
    return "LootSystem";
}
