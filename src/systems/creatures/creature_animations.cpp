#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "creatures_system.hpp"

void CreatureSystem::animation_system() {
    registry.creatures.for_each([&](const Entity& e, Creature& creature) {
        if (!registry.transforms.has(e) || !registry.motions.has(e)) {
            return;
        }

        if (creature.state == CreatureState::ATTACK) {
            return;
        }

        // set facing direction
        const auto& motion = registry.motions.get(e);
        if (std::abs(motion.velocity.x) > 1e-3f) {
            auto& transform = registry.transforms.get(e);
            const float base_scale = creature_definitions[creature.type].scale;
            transform.scale.x = base_scale * (motion.velocity.x < 0.f ? 1.f : -1.f);
        }
    });
}
