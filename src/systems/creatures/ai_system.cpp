#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "creatures_system.hpp"

void CreatureSystem::ai_system(const float elapsed_ms) {
    const vec2& player_pos = g_player.transform().position;

    // Update the AI of all creatures
    registry.creatures.for_each([&](const Entity& e, Creature& creature) {
        if (!registry.transforms.has(e) || !registry.motions.has(e)) {
            logger.info("Creature entity %d missing motion or transforms", e.id());
            return;
        }

        const Transform& transform = registry.transforms.get(e);
        Motion& motion = registry.motions.get(e);

        const CreatureDefinition& def = creature_definitions[creature.type];

        if (def.ai_update == nullptr) {
            return;
        }
        // Calculate the distance to the player and create the AI context for the creature
        const float dist_to_player = length(transform.position - player_pos);
        AIContext ctx{creature, transform, motion, player_pos, dist_to_player, elapsed_ms};

        // Update the AI of the creature
        def.ai_update->update(ctx);
    });
}

void CreatureSystem::animation_system() {
    // Update the animation state of all creatures
    registry.creatures.for_each([&](const Entity& e, Creature& creature) {
        if (!registry.sprites.has(e) || !registry.transforms.has(e) || !registry.motions.has(e)) {
            return;
        }

        // Flip transform based on horizontal velocity
        const auto& motion = registry.motions.get(e);
        if (motion.velocity.x != 0.f) {
            auto& transform = registry.transforms.get(e);

            // if moving left, look left, otherwise look right
            const float base_scale = creature_definitions[creature.type].scale;
            transform.scale.x = base_scale * (motion.velocity.x < 0.f ? 1.f : -1.f);
        }

        if (creature.ani_state == creature.last_ani_state) {
            return;
        }

        // Get the texture corresponding to the current animation state of the creature and set it to the sprite
        const CreatureDefinition& def = creature_definitions[creature.type];
        if (def.textures.empty()) {
            return;
        }

        auto it = def.textures.find(creature.ani_state);
        if (it == def.textures.end()) {
            return;
        }

        // Set the texture of the sprite to the texture corresponding to the current animation state of the creature
        Sprite& sprite = registry.sprites.get(e);
        SpriteHandler::set_texture_of_sprite(sprite, it->second);
        creature.last_ani_state = creature.ani_state;
    });
}
