#include "creatures_system.hpp"

void Creature_Systems::creatures_movement_system(float elapsed_ms) {
    vec2 player_pos = g_player.motion().position;

    // increase divisor for smaller steps
    float dt = elapsed_ms / 1000.f;

    for (Entity e : registry.creatures.entities) {
        Creature& creature = registry.creatures.get(e);
        Motion& motion = registry.motions.get(e);

        vec2 target = motion.position;

        switch (creature.state) {
            case Creature_State::CHASING: {
                // use the player as a target
                target = player_pos;
                break;
            }
            case Creature_State::WANDERING: {
                creature.wanderCooldown -= elapsed_ms;

                if (creature.wanderCooldown <= 0.f) {
                    // pick a random mangitude to move in
                    float rx = Randomizer::get_random_float(-250.0, 250.0f);
                    float ry = Randomizer::get_random_float(-250.0, 250.0f);

                    rx = remove_small_magnitues(rx, MIN_MOVEMENT);
                    ry = remove_small_magnitues(ry, MIN_MOVEMENT);

                    // check if we can walk there
                    vec2 candidate = motion.position + vec2(rx, ry);

                    if (candidate.x < 0.f || candidate.x >= SAFE_SCREEN_WIDTH ||
                        candidate.y < 0.f || candidate.y >= SAFE_SCREEN_HEIGHT) {
                        break;
                    }

                    if (Map::get_instance()->is_walkable({1.f, 1.f},
                                                         candidate) &&
                        candidate.x >= 0.f && candidate.x < SAFE_SCREEN_WIDTH &&
                        candidate.y >= 0.f && candidate.y < SAFE_SCREEN_HEIGHT) {
                        target = candidate;
                    }

                    creature.wanderCooldown = WANDER_COOLDOWN;
                }

                break;
            }
            case Creature_State::IDLE: {
                continue;
            }
            case Creature_State::ATTACKING: {
                continue;
            }
        }

        // get direction to move in
        vec2 direction = target - motion.position;

        float dist = length(direction);
        // normalize direction
        if (dist > 0.001f) {
            direction /= dist;
            motion.velocity = direction * creature.speed;
        } else {
            motion.velocity = {0.f, 0.f};
        }
        // final check to move and update to new pos
        vec2 new_pos = motion.position + motion.velocity * dt;

        // final clamp to prevent going out of bounds
        new_pos.x = std::clamp(new_pos.x, 0.f, SAFE_SCREEN_WIDTH);
        new_pos.y = std::clamp(new_pos.y, 0.f, SAFE_SCREEN_HEIGHT);

        if (new_pos.x < 0.f || new_pos.x >= SAFE_SCREEN_WIDTH ||
            new_pos.y < 0.f || new_pos.y >= SAFE_SCREEN_HEIGHT) {
            motion.velocity = {0, 0};
            continue;
        }

        if (Map::get_instance()->is_walkable({1.f, 1.f}, new_pos)) {
            motion.position = new_pos;
        } else {
            motion.velocity = {0, 0};
        }
    }
};

float Creature_Systems::remove_small_magnitues(float num, float min_val) {
    if (num > -min_val && num < min_val) {
        if (num >= 0.0f) {
            return min_val;
        } else {
            return -min_val;
        }
    }
    return num;
};
