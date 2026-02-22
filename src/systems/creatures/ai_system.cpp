#include "creatures_system.hpp"

void Creature_Systems::creatures_ai_system() {
    const vec2& player_pos = g_player.transform().position;

    for (const Entity& e : registry.creatures.entities) {
        Creature& creature = registry.creatures.get(e);
        const Transform& transform = registry.transforms.get(e);

        const bool is_deadly = registry.deadlys.has(e);

        const float dist = glm::length(transform.position - player_pos);

        if (is_deadly) {
            if (dist < creature.attack_radius) {
                creature.state = CreatureState::ATTACKING;
            } else if (dist < creature.detection_radius) {
                creature.state = CreatureState::CHASING;
            } else {
                creature.state = CreatureState::WANDERING;
            }
        } else {
            if (dist < WANDER_DIST) {
                creature.state = CreatureState::WANDERING;
            } else {
                creature.state = CreatureState::IDLE;
            }
        }
    }
}
