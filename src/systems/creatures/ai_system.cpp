#include "creatures_system.hpp"

void creature_ai_system() {
    const vec2& player_pos = g_player.motion().position;

    for (Entity e : registry.creatures.entities) {
        Creature &creature = registry.creatures.get(e);
        Motion &motion = registry.motions.get(e);

        bool isDeadly = registry.deadlys.has(e);

        float dist = length(player_pos - motion.position);

        if (isDeadly) {
            if (dist < creature.attackRadius) {
                creature.state = Creature_State::ATTACKING;
            } else if (dist < creature.detectionRadius) {
                creature.state = Creature_State::CHASING;
            } else {
                creature.state = Creature_State::WANDERING;
            }
        } else {
            if (dist < WANDER_DIST) {
                creature.state = Creature_State::WANDERING;
            } else {
                creature.state = Creature_State::IDLE;
            }
        }
    }
};
