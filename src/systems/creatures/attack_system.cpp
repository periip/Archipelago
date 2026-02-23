#include "creatures_system.hpp"

void CreatureSystem::attack_system() {
    auto* pcs = PlayerControlSystem::get_instance();
    if (!pcs || !pcs->is_attacking()) {
        return;
    }

    // Only allow attacking enemies if the player has a sword
    if (!g_player.has_items(SHELL_SWORD)) {
        return;
    }

    const Transform& player_transform = g_player.transform();

    for (Entity& e : registry.creatures.entities) {
        const Creature& creature = registry.creatures.get(e);

        const CreatureDefinition& def = creature_definitions[creature_type_cast(creature.type)];

        const Transform& transform = registry.transforms.get(e);
        const float dist = length(transform.position - player_transform.position);

        if (dist <= creature.attack_radius && creature.state == CreatureState::ATTACKING) {
            registry.remove_all_components_of(e);
            return;
        }
    }
}
