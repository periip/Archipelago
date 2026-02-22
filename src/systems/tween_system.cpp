#include "tween_system.hpp"

#include "core/ecs/registry.hpp"

void TweenSystem::initialize(const Config& a_config) {
    logger = Logger("TweenSystem", LoggerCategory::Render);
    config = a_config;
    const int a_priority = config.get<int>("priority");
    GameSystem::initialize(a_priority);

    logger.info("Successfully initialized TweenSystem with priority %d", a_priority);
}

void TweenSystem::step(float dt) {
    auto& entities = registry.tweens.entities;
    auto& components = registry.tweens.components;

    for (size_t i = 0; i < entities.size(); i++) {
        auto& entity = entities[i];
        auto& tween = components[i];

        // Update internal timer
        tween.timer += dt;

        // Move on to the next keyframe if needed
        while (tween.index < static_cast<int>(tween.keyframes.size()) &&
               tween.timer > tween.keyframes[tween.index].time) {
            tween.timer -= tween.keyframes[tween.index].time;
            tween.index++;
        }

        if (tween.index == static_cast<int>(tween.keyframes.size())) {
            // Destroy tween component since it's done
            clear_list.emplace_back(entity, tween.destroy_on_complete);
            continue;
        }

        update_state(tween);
    }

    for (auto [entity, destroy_on_complete] : clear_list) {
        if (destroy_on_complete) {
            logger.info("Destroying entity %d...", entity.id());
            registry.remove_all_components_of(entity);
        } else {
            logger.info("Removing Tween component from entity %d...", entity.id());
            registry.tweens.remove(entity);
        }
    }

    clear_list.clear();
}

void TweenSystem::update_state(Tween& tween) {
    // Obtain the keyframes
    auto& state = tween.curr_state;
    auto& prev_frame = tween.keyframes[tween.index - 1];
    auto& next_frame = tween.keyframes[tween.index];

    // Calculate the blending function
    auto time = tween.timer;
    auto p = (*state.func)(time / next_frame.time);

    // Update the attributes
    state.transform.scale = (1.f - p) * prev_frame.transform.scale + p * next_frame.transform.scale;
    state.transform.position = (1.f - p) * prev_frame.transform.position + p * next_frame.transform.position;
    state.transform.rotation = (1.f - p) * prev_frame.transform.rotation + p * next_frame.transform.rotation;
    state.color = (1.f - p) * prev_frame.color + p * next_frame.color;
}
