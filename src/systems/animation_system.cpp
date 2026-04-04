#include "animation_system.hpp"

#include "core/ecs/registry.hpp"
#include "render/animation_state_handler.hpp"
#include "render/sprite_handler.hpp"
#include "systems/animation_system.hpp"

void AnimationSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void AnimationSystem::step(float dt) {
    registry.animates.for_each([&](const Entity& entity, Animate& animate) {
        if (!registry.sprites.has(entity)) {
            if (registry.creatures.has(entity) && registry.creatures.get(entity).state == CreatureState::DEAD) {
                return;
            }
            logger.error("Animate component requires Sprite but entity %d does not have one, skipping", entity.id());
        }

        if (!registry.sprites.has(entity)) {
            if (registry.creatures.has(entity) && registry.creatures.get(entity).state == CreatureState::DEAD) {
                return;
            }
            logger.warn("Animate component on entity %d has no Sprite, skipping animation update", entity.id());
            return;
        }

        // Sync animate to sprite
        auto& sprite = registry.sprites.get(entity);

        animate.timer -= dt;
        while (animate.timer < 0.f) {
            auto& animate_item = animate.item_stack.back();
            animate.timer += animate_item.interval;
            const bool verdict = SpriteHandler::set_frame_of_sprite(sprite, sprite.frame + 1, !animate_item.loop);
            if (!verdict) {
                // Animation is not a loop and it has been completed
                if (animate_item.pop_when_complete) {
                    // If creature is dead, don't pop back to idle
                    if (registry.creatures.has(entity) && registry.creatures.get(entity).state == CreatureState::DEAD) {
                        AnimationStateHandler::pop_animate_item(animate, sprite);
                        registry.sprites.remove(entity);
                        registry.animates.remove(entity);
                        return;
                    } else {
                        AnimationStateHandler::pop_animate_item(animate, sprite);
                    }
                }
                // Else just stay at the last frame, do nothing
            }
        }
    });
}

std::string AnimationSystem::get_system_name() {
    return "AnimationSystem";
}
