#include "npc_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/logger.hpp"

void NPCSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);
    logger = Logger("NPCSystem", LoggerCategory::System);
}

void NPCSystem::step(float /*dt*/) {
    registry.interacteds.for_each([&](const Entity& entity, const auto&) {
        if (!registry.npcs.has(entity)) {
            return;
        }

        const auto& npc = registry.npcs.get(entity);
        if (npc.name == "Old Man") {
            RenderSystem::get_instance()->get_ui().get_old_man_screen().show();
            Game::get_instance()->state = Game::State::PAUSED;
        }
    });
}

std::string NPCSystem::get_system_name() {
    return "NPCSystem";
}
