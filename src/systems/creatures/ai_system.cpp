#include "creatures_system.hpp"

void Creature_Systems::creatures_ai_system() {
    const vec2& player_pos = g_player.motion().position;

    for (const Entity& const e : registry.creatures.entities) {
        Creature& creature = registry.creatures.get(e);
        Motion const& motion = registry.motions.get(e);

        bool const is_deadly = registry.deadlys.has(e);

        float const dist = glm::length(motion.position - player_pos);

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
