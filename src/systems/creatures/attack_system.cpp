#include "creatures_system.hpp"

void Creature_Systems::creatures_attack_system(float /*elapse_ms*/) {
    auto* pcs = PlayerControlSystem::get_instance();
    if (!pcs || !pcs->is_attacking()) {
        return;
    }

    // Only allow attacking enemies if the player has a sword
    if (!g_player.has_items(SHELL_SWORD)) {
        return;
    }

    const Transform& player_transform = g_player.transform();

    for (const Entity& e : registry.creatures.entities) {
        if (!registry.deadlys.has(e)) {
            continue;
        }

        const Creature& creature = registry.creatures.get(e);
        const Transform& transform = registry.transforms.get(e);
        const float dist = length(transform.position - player_transform.position);

        if (dist <= creature.attack_radius && creature.state == CreatureState::ATTACKING) {
            registry.remove_all_components_of(e);
            return;
        }
    }
}
