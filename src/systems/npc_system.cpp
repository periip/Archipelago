#include "npc_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/logger.hpp"

void NPCSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);
    logger = Logger("NPCSystem", LoggerCategory::System);
}

void NPCSystem::step(float /*dt*/) {
    registry.npcs.for_each([&](const Entity& entity, const auto& npc) {
        if (!registry.interacteds.has(entity)) {
            return;
        }

        if (npc.name == "Old Man") {
            RenderSystem::get_instance()->get_ui().get_old_man_screen().show();
            Game::get_instance()->state = Game::State::PAUSED;
        }

        registry.interacteds.remove(entity);
    });
}

std::string NPCSystem::get_system_name() {
    return "NPCSystem";
}
