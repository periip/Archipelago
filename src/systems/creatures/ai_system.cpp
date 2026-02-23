#include "creatures_system.hpp"

void CreatureSystem::ai_system() {
    const vec2& player_pos = g_player.transform().position;

    for (const Entity& e : registry.creatures.entities) {
        Creature& creature = registry.creatures.get(e);
        const Transform& transform = registry.transforms.get(e);

        const CreatureDefinition& def = creature_definitions[creature_type_cast(creature.type)];
        const float dist = glm::length(transform.position - player_pos);

        switch (def.behavior) {
            case CreatureBehavior::HOSTILE:
                if (dist < creature.attack_radius) {
                    creature.state = CreatureState::ATTACKING;
                } else if (dist < creature.detection_radius) {
                    creature.state = CreatureState::CHASING;
                } else {
                    creature.state = CreatureState::WANDERING;
                }
                break;

            case CreatureBehavior::NEUTRAL:
                // if the player is close, chase them, if they are very close, attack them, otherwise wander
                if (dist < creature.attack_radius) {
                    creature.state = CreatureState::ATTACKING;
                } else if (dist < creature.detection_radius) {
                    creature.state = CreatureState::CHASING;
                } else if (dist < WANDER_DIST) {
                    creature.state = CreatureState::WANDERING;
                } else {
                    creature.state = CreatureState::IDLE;
                }
                break;

            case CreatureBehavior::PASSIVE:
                if (dist < creature.detection_radius) {
                    creature.state = CreatureState::WANDERING;
                } else {
                    creature.state = CreatureState::IDLE;
                }
                break;
        }
    }
}
