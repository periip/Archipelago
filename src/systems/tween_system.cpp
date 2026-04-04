#include "tween_system.hpp"

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/pch.hpp"
#include "glm/ext/matrix_float3x3.hpp"
#include "systems/cleanup_system.hpp"
#include "tween/easing_functions.hpp"

void TweenSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority, LoggerCategory::Render);
}

void TweenSystem::step(float dt) {
    registry.tweens.for_each([&](const Entity& entity, Tween& tween) {
        // Update internal timer
        tween.timer += dt;

        // Move on to the next keyframe if needed
        while (tween.index < static_cast<int>(tween.keyframes.size()) &&
               tween.timer > tween.keyframes[tween.index].time) {
            tween.timer -= tween.keyframes[tween.index].time;
            tween.index++;
        }

        if (tween.index == static_cast<int>(tween.keyframes.size())) {
            if (tween.loop && tween.keyframes.size() > 1) {
                // Restart from the first frame and keep any overflow time.
                float loop_duration = 0.f;
                for (size_t i = 1; i < tween.keyframes.size(); i++) {
                    loop_duration += tween.keyframes[i].time;
                }

                tween.index = 1;
                tween.curr_state = tween.keyframes[0];

                if (loop_duration > 0.f) {
                    tween.timer = std::fmod(tween.timer, loop_duration);
                    while (tween.index < static_cast<int>(tween.keyframes.size()) &&
                           tween.timer > tween.keyframes[tween.index].time) {
                        tween.timer -= tween.keyframes[tween.index].time;
                        tween.index++;
                    }
                } else {
                    tween.timer = 0.f;
                }
            } else {
                // Destroy tween component since it's done
                clear_list.emplace_back(entity, tween.destroy_on_complete);
                return;
            }
        }

        update_state(tween);
    });

    for (const auto& [entity, destroy_on_complete] : clear_list) {
        if (destroy_on_complete) {
            logger.info("Destroying entity %d...", entity.id());
            if (registry.tweens.has(entity) && registry.transforms.has(entity)) {
                registry.remove_all_components_of(entity);
            }
        } else {
            logger.info("Removing Tween component from entity %d...", entity.id());
            if (registry.tweens.has(entity)) {
                registry.tweens.remove(entity);
            }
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
    auto p = get_easing_function(next_frame.func)(time / next_frame.time);

    // Update the model matrix based on the tweening parameters
    auto lerped_rotation = radians((1.f - p) * prev_frame.rotation + p * next_frame.rotation);
    auto lerped_scale = (1.f - p) * prev_frame.scale + p * next_frame.scale;
    auto scale_model = mat3{{lerped_scale.x, 0.f, 0.f}, {0.f, lerped_scale.y, 0.f}, {0.f, 0.f, 1.f}};
    auto rotation_model = mat3{{cos(lerped_rotation), sin(lerped_rotation), 0.f},
                               {-sin(lerped_rotation), cos(lerped_rotation), 0.f},
                               {0.f, 0.f, 1.f}};
    if (next_frame.scale_anchor != vec2(0.f)) {
        auto scale_anchor_model = mat3{{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {next_frame.scale_anchor, 1.f}};
        state.pre_model = scale_anchor_model * scale_model * inverse(scale_anchor_model);
    } else {
        state.pre_model = scale_model;
    }

    if (next_frame.rotation_anchor != vec2(0.f)) {
        auto rotation_anchor_model = mat3{{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {next_frame.rotation_anchor, 1.f}};
        state.pre_model = rotation_anchor_model * rotation_model * inverse(rotation_anchor_model) * state.pre_model;
    } else {
        state.pre_model = rotation_model * state.pre_model;
    }

    state.post_model = {{1.f, 0.f, 0.f},
                        {0.f, 1.f, 0.f},
                        {(1.f - p) * prev_frame.position + p * next_frame.position, 1.f}};
    state.color = (1.f - p) * prev_frame.color + p * next_frame.color;
}

std::string TweenSystem::get_system_name() {
    return "TweenSystem";
}

void TweenSystem::reset() {
    registry.tweens.for_each(
        [&](const Entity& e, const auto& /*t*/) { CleanupSystem::get_instance()->to_remove.emplace(e); });
}
