#include "creatures_system.hpp"

void creature_movment_system(float elapsed_ms) {
    vec2 player_pos = g_player.motion().position;

    for (Entity e : registry.creatures.entities) {
        Creature& creature = registry.creatures.get(e);
        Motion& motion = registry.motions.get(e);

        switch (creature.state) {
            case Creature_State::CHASING: {
                vec2 direction = (player_pos - motion.position);
                motion.velocity.x = direction.x * creature.speed;
                motion.velocity.y = direction.y * creature.speed;
                break;
            }
            case Creature_State::WANDERING: {
                creature.wanderCooldown -= elapsed_ms;

                
                if (creature.wanderCooldown <= 0.0f){

                    int xPos = WANDER_MIN + (std::rand() % (WANDER_MAX - WANDER_MIN + 1));
                    int yPos = WANDER_MIN + (std::rand() % (WANDER_MAX - WANDER_MIN + 1));

                    creature.targetPosition =
                        motion.position + vec2(xPos, yPos);
                    creature.wanderCooldown = WANDER_COOLDOWN;

                    vec2 direction =
                        (creature.targetPosition - motion.position);

                    // turn direction into a unit vector
                    float len = sqrt(direction.x * direction.x +
                                     direction.y * direction.y);

                    if (len > 0.0001f) {
                        direction /= len;
                    }

                    motion.velocity.x = direction.x * creature.speed;
                    motion.velocity.y = direction.y * creature.speed;
                    break;
                }
            }
            case Creature_State::IDLE: {
                motion.velocity = {0, 0};
                break;
            }
            case Creature_State::ATTACKING: {
                motion.velocity = {0, 0};
                break;
            }
        }
    }
};
