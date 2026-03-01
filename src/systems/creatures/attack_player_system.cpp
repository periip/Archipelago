#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "creatures_system.hpp"
#include "systems/player_control_system.hpp"

// TODO(gurman): This is not the system for the player to be
// attacking enemies its for enemies to attack the player
void CreatureSystem::attack_player_system() {
    auto* pcs = PlayerControlSystem::get_instance();
    if (!pcs || !pcs->is_attacking()) {
        return;
    }

    // Only allow attacking enemies if the player has a sword
    if (!g_player.has_items(SHELL_SWORD)) {
        return;
    }

    const Transform& player_transform = g_player.transform();

    registry.creatures.for_each([&](const Entity& e, const Creature& creature) {
        const Transform& transform = registry.transforms.get(e);
        const float dist = length(transform.position - player_transform.position);
        if (dist <= creature.attack_radius && creature.state == CreatureState::ATTACKING) {
            registry.remove_all_components_of(e);
        }
    });
}
