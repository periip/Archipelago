#include "animation_system.hpp"

#include "core/ecs/registry.hpp"
#include "render/sprite_handler.hpp"
#include "systems/animation_system.hpp"

void AnimationSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void AnimationSystem::step(float dt) {
    registry.animates.for_each([&](const Entity& entity, Animate& animate) {
        if (!registry.sprites.has(entity)) {
            logger.error("Animate component requires Sprite but entity %d does not have one, skipping", entity.id());
        }

        auto& sprite = registry.sprites.get(entity);
        animate.timer -= dt;
        while (animate.timer < 0.f) {
            animate.timer += animate.interval;
            const bool verdict = SpriteHandler::set_frame_of_sprite(sprite, sprite.frame + 1, !animate.loop);
            if (!verdict) {
                // Animation is not a loop and it has been completed
                clear_list.push_back(entity);
            }
        }
    });

    for (const auto& entity : clear_list) {
        registry.animates.remove(entity);
    }

    clear_list.clear();
}

std::string AnimationSystem::get_system_name() {
    return "AnimationSystem";
}
