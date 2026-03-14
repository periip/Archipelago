#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "creatures_system.hpp"
#include "render/sprite_handler.hpp"

void CreatureSystem::animation_system() {
    registry.creatures.for_each([&](const Entity& e, Creature& creature) {
        if (!registry.sprites.has(e) || !registry.transforms.has(e) || !registry.motions.has(e)) {
            return;
        }

        // set facing direction
        const auto& motion = registry.motions.get(e);
        if (motion.velocity.x != 0.f) {
            auto& transform = registry.transforms.get(e);
            const float base_scale = creature_definitions[static_cast<size_t>(creature.type)].scale;
            transform.scale.x = base_scale * (motion.velocity.x < 0.f ? 1.f : -1.f);
        }

        // if not state change here, stop
        if (creature.ani_state == creature.last_ani_state) {
            return;
        }

        const CreatureDefinition& def = creature_definitions[static_cast<size_t>(creature.type)];
        auto it = def.textures.find(creature.ani_state);

        // if missing texture, idle fallback
        if (it == def.textures.end()) {
            it = def.textures.find(AnimationState::IDLE);
        }

        // apply texture
        if (it != def.textures.end()) {
            Sprite& sprite = registry.sprites.get(e);
            const SpriteSheetInfo& info = it->second;
            SpriteHandler::set_texture_of_sprite(sprite, info.path);
            sprite.sheet_row = info.row;
            sprite.frame_count = info.frame_count;
            sprite.frame = 0;

            creature.last_ani_state = creature.ani_state;
        }
    });
}
