#include "core/map.hpp"
#include "creatures_system.hpp"

void Creature_Systems::creatures_movement_system(float elapsed_ms) {
    const vec2 player_pos = g_player.transform().position;
    const float safe_screen_width =
        static_cast<float>(RenderSystem::get_instance()->get_window_width()) * SAFE_SCREEN_WIDTH_PERCENT;
    const float safe_screen_height =
        static_cast<float>(RenderSystem::get_instance()->get_window_height()) * SAFE_SCREEN_HEIGHT_PERCENT;

    for (const Entity& e : registry.creatures.entities) {
        Creature& creature = registry.creatures.get(e);
        const Transform& transform = registry.transforms.get(e);
        Motion& motion = registry.motions.get(e);

        vec2 target = transform.position;

        switch (creature.state) {
            case CreatureState::CHASING: {
                // use the player as a target
                target = player_pos;
                break;
            }
            case CreatureState::WANDERING: {
                creature.wander_cooldown -= elapsed_ms;

                if (creature.wander_cooldown <= 0.f) {
                    // pick a random mangitude to move in
                    float rx = Randomizer::get_random_float(-250.0, 250.0f);
                    float ry = Randomizer::get_random_float(-250.0, 250.0f);

                    rx = remove_small_magnitues(rx, MIN_MOVEMENT);
                    ry = remove_small_magnitues(ry, MIN_MOVEMENT);

                    // check if we can walk there
                    const vec2 candidate = transform.position + vec2(rx, ry);

                    if (!Map::get_instance()->in_bounds(candidate)) {
                        break;
                    }

                    if (Map::get_instance()->is_walkable({1.f, 1.f}, candidate) && candidate.x >= 0.f &&
                        candidate.x < safe_screen_width && candidate.y >= 0.f && candidate.y < safe_screen_height) {
                        target = candidate;
                    }

                    creature.wander_cooldown = WANDER_COOLDOWN;
                }

                break;
            }
            case CreatureState::IDLE:
            case CreatureState::ATTACKING: {
                continue;
            }
        }

        // get direction to move in
        vec2 direction = target - transform.position;

        const float dist = length(direction);
        // normalize direction
        if (dist > 0.001f) {
            direction /= dist;
            motion.velocity = direction * creature.speed;
        } else {
            motion.velocity = {0.f, 0.f};
        }
    }
};

float Creature_Systems::remove_small_magnitues(float num, float min_val) {
    if (num > -min_val && num < min_val) {
        if (num >= 0.0f) {
            return min_val;
        }
        return -min_val;
    }
    return num;
};
