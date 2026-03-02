#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "creatures_system.hpp"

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
        // Find texture for current state, fall back to IDLE if missing
        auto it = def.textures.find(creature.ani_state);
        if (it == def.textures.end()) {
            // logger.warn("Creature '%s' missing texture for ani_state %d, falling back to IDLE", def.name.c_str(),
            //             static_cast<int>(creature.ani_state));
            it = def.textures.find(AnimationState::IDLE);
            if (it == def.textures.end()) {
                logger.error("Creature '%s' has no IDLE fallback texture", def.name.c_str());
                return;
            }
            // Snap state back to IDLE so we don't keep warning every frame
            creature.ani_state = AnimationState::IDLE;
        }

        // Set the texture of the sprite to the texture corresponding to the current animation state of the creature
        if (creature.last_ani_state != creature.ani_state) {
            Sprite& sprite = registry.sprites.get(e);
            SpriteHandler::set_texture_of_sprite(sprite, it->second);
            creature.last_ani_state = creature.ani_state;
        }
    });
}
