#include "core/map.hpp"
#include "creatures_system.hpp"

void CreatureSystem::movement_system(float elapsed_ms) {
    const vec2 player_pos = g_player.transform().position;

    for (const Entity& e : registry.creatures.entities) {
        Creature& creature = registry.creatures.get(e);
        const Transform& transform = registry.transforms.get(e);
        Motion& motion = registry.motions.get(e);

        vec2 target = transform.position;

        switch (creature.state) {
            case CreatureState::CHASING: {
                // use the player as a target
                creature.target_position = player_pos;
                break;
            }
            case CreatureState::WANDERING: {
                creature.wander_cooldown -= elapsed_ms;

                if (creature.wander_cooldown <= 0.f) {
                    creature.target_position = pick_wander_target(transform.position);
                    creature.wander_cooldown = WANDER_COOLDOWN;
                }

                break;
            }
            case CreatureState::IDLE:
            case CreatureState::ATTACKING: {
                motion.velocity = {0.f, 0.f};
                continue;
            }
        }

        // get direction to move in
        vec2 direction = creature.target_position - transform.position;

        const float dist = length(direction);
        // normalize direction
        if (dist > 4.0f) {
            motion.velocity = (direction / dist) * creature.speed;
        } else {
            motion.velocity = {0.f, 0.f};
        }
    }
};

vec2 CreatureSystem::pick_wander_target(const vec2& origin) {
    for (int attempt = 0; attempt < 5; attempt++) {
        float rx = Randomizer::get_random_float(-250.0, 250.0f);
        float ry = Randomizer::get_random_float(-250.0, 250.0f);

        rx = remove_small_magnitudes(rx, MIN_MOVEMENT);
        ry = remove_small_magnitudes(ry, MIN_MOVEMENT);

        const vec2 candidate = origin + vec2(rx, ry);

        if (Map::get_instance()->in_bounds(candidate) && Map::get_instance()->is_walkable({1.f, 1.f}, candidate) &&
            candidate.x >= 0.f && candidate.x < SAFE_SCREEN_WIDTH && candidate.y >= 0.f &&
            candidate.y < SAFE_SCREEN_HEIGHT) {
            return candidate;
        }
    }
    return origin;
}

float CreatureSystem::remove_small_magnitudes(float num, float min_val) {
    if (num > -min_val && num < min_val) {
        if (num >= 0.0f) {
            return min_val;
        }
        return -min_val;
    }
    return num;
};
