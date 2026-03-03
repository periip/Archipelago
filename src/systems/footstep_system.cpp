#include "footstep_system.hpp"

#include <glm/gtx/norm.hpp>

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/sound_engine.hpp"

void FootstepSystem::step(const float dt) {
    for (const Entity& entity : registry.footsteps.entities) {
        if (!registry.motions.has(entity) || !registry.transforms.has(entity)) {
            continue;
        }

        const auto& motion = registry.motions.get(entity);
        if (length2(motion.velocity) < 1e-6f) {
            continue;
        }

        auto& footstep = registry.footsteps.get(entity);
        footstep.timer_ms -= dt;

        if (footstep.timer_ms <= 0.f) {
            footstep.timer_ms = footstep.frequency_ms;

            const std::string sound_group = "footsteps/" + footstep.sound_group_id;
            const vec2 position = registry.transforms.get(entity).position;

            SoundEngine::get_instance()->play_sound_random_positional(sound_group, position, 50.f, footstep.volume);
        }
    }
}

std::string FootstepSystem::get_system_name() {
    return "FootstepSystem";
}
