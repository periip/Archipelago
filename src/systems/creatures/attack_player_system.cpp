#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "core/world_init.hpp"
#include "creature_constants.hpp"
#include "systems/creatures/creatures_system.hpp"

void CreatureSystem::attack_player_system(float /*elapsed_ms*/) {
    const Entity player_entity = g_player.entity();

    if (g_player.dead()) {
        registry.creatures.for_each([&](const Entity& creature, Creature& c) {
            if (c.state != CreatureState::ATTACKING) {
                return;
            }

            c.state = CreatureState::IDLE;
            c.ani_state = AnimationState::IDLE;
            if (registry.motions.has(creature)) {
                registry.motions.get(creature).velocity = {0.f, 0.f};
            }
        });
        return;
    }

    if (!registry.healths.has(player_entity)) {
        return;
    }

    const vec2& p_pos = registry.transforms.get(player_entity).position;

    registry.creatures.for_each([&](const Entity& entity, Creature& creature) {
        if (creature.state != CreatureState::ATTACK) {
            return;
        }

        // Switch back to idle state after the attack timer is over
        if (creature.timers.attack_timer < 0.f) {
            // TODO(Alex): change to more sophisticated FSM so that timers don't have to reset manually
            // TODO(Alex): add unique attack cooldown for each mobs
            creature.timers.attack_cooldown = ATTACK_COOLDOWN;
            creature.state = CreatureState::IDLE;
            return;
        }

        // If the hit timer is not over yet, do not create attack trigger
        if (creature.timers.hit_timer > 0.f) {
            return;
        }

        // Create an attack trigger towards the player
        const vec2& c_pos = registry.transforms.get(entity).position;
        const vec2 direction = p_pos - c_pos;
        const float angle = degrees(atan(direction.y, direction.x));

        // TODO(gurman): Creature configs for attacks
        create_attack_trigger(creature.attack_damage, creature.attack_range, {}, {}, true, c_pos, angle);
        const std::string group_id = to_snake_case(creature_definitions[creature.type].name);
        if (registry.transforms.has(entity)) {
            SoundEngine::get_instance()->play_sound_random_positional(
                "attack/" + group_id, registry.transforms.get(entity).position, 100.f, 0.7f);
        }

        // TODO(Alex): add hit reset attribute for each mobs (the mobs can do floor(attack_timer / hit_timer) hits
        // during one attack window)
        creature.timers.hit_timer = ATTACK_COOLDOWN;
    });
}
