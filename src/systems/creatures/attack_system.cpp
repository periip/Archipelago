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

    const Motion& player_motion = g_player.motion();

    for (const Entity& const e : registry.creatures.entities) {
        if (!registry.deadlys.has(e)) {
            continue;
        }

        Creature const& creature = registry.creatures.get(e);
        Motion const& motion = registry.motions.get(e);
        float const dist = length(motion.position - player_motion.position);

        if (dist <= creature.attack_radius &&
            creature.state == CreatureState::ATTACKING) {
            registry.remove_all_components_of(e);
            return;
        }
    }
}
