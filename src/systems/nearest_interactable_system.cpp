#include "nearest_interactable_system.hpp"

#include <limits>

#include "core/common.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "glm/common.hpp"
#include "render/anchors.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "systems/game_system.hpp"

void NearestInteractableSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void NearestInteractableSystem::step([[maybe_unused]] float dt) {
    float closest_distance = std::numeric_limits<float>::max();
    Entity nearest_entity(0);
    registry.nearbys.for_each([&closest_distance, &nearest_entity](Entity& entity, [[maybe_unused]] const auto& _) {
        if (registry.interactables.has(entity)) {
            const Interactable& interactable = registry.interactables.get(entity);
            bool ok = true;
            for (const auto& req : interactable.a_requisites) {
                ok &= g_player.inventory().items.count(req);
            }
            if (ok) {
                const auto& item_transform = registry.transforms.get(entity);
                const float curr_distance = glm::length2(item_transform.position - g_player.transform().position);
                if (curr_distance < closest_distance) {
                    closest_distance = curr_distance;
                    nearest_entity = entity;
                }
            }
        }
    });

    if (nearest_entity && registry.nearests.entities.size() &&
        nearest_entity.id() == registry.nearests.entities.front()) {
        // No update
        return;
    }

    // For now, I just assume that nearest item will contain a UI component which indicates that it can be picked up
    // with button E Therefore, I just use a silly method of clearing and re-adding the button E sprite each time, which
    // is very inextensible
    registry.nearests.for_each([](const Entity& entity, [[maybe_unused]] const auto& _) {
        auto& transform = registry.transforms.get(entity);
        for (const auto& child : transform.children) {
            registry.remove_all_components_of(child);
        }
        transform.children.clear();
    });
    registry.nearests.clear();

    if (nearest_entity) {
        registry.nearests.emplace(nearest_entity);
        auto& nearest_transform = registry.transforms.get(nearest_entity);
        // Create E button
        auto e = Entity();
        const float lateral = g_player.transform().position.x - nearest_transform.position.x;
        registry.sprites.insert(e, SpriteHandler::create_sprite("keys_ui/key_e", LayerType::EFFECTS,
                                                                sign(lateral) == -1 ? Anchors::LEFT : Anchors::RIGHT));
        registry.transforms.emplace(e, e, nearest_entity, vec2(0.f), -nearest_transform.rotation, vec2(.025f),
                                    nearest_transform);
    }
}

std::string NearestInteractableSystem::get_system_name() {
    return "NearestInteractableSystem";
}
