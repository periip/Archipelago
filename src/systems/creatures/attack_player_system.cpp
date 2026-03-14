#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "core/world_init.hpp"
#include "systems/creatures/creatures_system.hpp"

void CreatureSystem::attack_player_system(float elapsed_ms) {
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

    registry.creatures.for_each([&](const Entity& creature, Creature& c) {
        if (c.state != CreatureState::ATTACKING) {
            return;
        }

        c.attack_cooldown -= elapsed_ms;

        if (c.attack_cooldown > 0.f) {
            return;
        }

        logger.debug("Creature is attempting to attack the player.");
        const vec2& c_pos = registry.transforms.get(creature).position;
        const vec2 direction = p_pos - c_pos;
        const float angle = degrees(atan(direction.y, direction.x));

        // TODO(gurman): Creature configs for attacks
        create_attack_trigger(c.attack_damage, c.attack_range, {}, {}, true, c_pos, angle);
        c.attack_cooldown = ATTACK_COOLDOWN;

        const std::string group_id = to_snake_case(creature_definitions[static_cast<size_t>(c.type)].name);
        if (registry.transforms.has(creature)) {
            SoundEngine::get_instance()->play_sound_random_positional(
                "attack/" + group_id, registry.transforms.get(creature).position, 100.f, 0.7f);
        }
    });
}
