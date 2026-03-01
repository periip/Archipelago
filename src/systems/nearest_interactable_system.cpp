#include "nearest_interactable_system.hpp"

#include <limits>

#include "core/common.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "glm/common.hpp"
#include "glm/matrix.hpp"
#include "render/anchors.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "render/utilities.hpp"
#include "systems/game_system.hpp"
#include "systems/player_control_system.hpp"

void NearestInteractableSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
    logger = Logger(get_system_name(), LoggerCategory::System);
    logger.info("Successfully initialized %s", get_system_name());
}

void NearestInteractableSystem::step([[maybe_unused]] float dt) {
    float closest_distance = std::numeric_limits<float>::max();
    Entity nearest_entity(0);
    registry.nearbys.for_each([&closest_distance, &nearest_entity](Entity& entity, const auto&) {
        if (registry.interactables.has(entity)) {
            const Interactable& interactable = registry.interactables.get(entity);
            bool ok = true;
            const auto& slots = g_player.equipable_slots;
            const int active_slot = PlayerControlSystem::get_instance()->get_active_slot();
            for (const auto& req : interactable.a_requisites) {
                ok &= (active_slot < static_cast<int>(slots.size()) && slots[active_slot] == req);
            }
            // for (const auto& req : interactable.a_requisites) {
            //     const auto& slots = g_player.equipable_slots;
            //     ok &= g_player.inventory().items.count(req);
            // }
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

    if (!nearest_entity) {
        clear_all_nearest();
        return;
    }

    // For now, I just assume that only one single nearest item will contain a UI component which indicates that it
    // can be picked up with button E. Therefore, I just use a silly method of checking the component which is very
    // inextensible
    auto& nearest_transform = registry.transforms.get(nearest_entity);
    // If lateral > 0, then player is on the right side of the item, else it is on the left side
    const float lateral = g_player.transform().position.x - nearest_transform.position.x;
    if (registry.nearests.entities.size() && nearest_entity.id() == registry.nearests.entities.front()) {
        auto& old_button_sprite = registry.sprites.get(nearest_transform.children.front());
        if (sign(old_button_sprite.anchor.x) * sign(lateral) < 0.f) {
            // No update
            return;
        }
    }

    clear_all_nearest();

    // Create an E button
    registry.nearests.emplace(nearest_entity);
    auto e = Entity();
    registry.sprites.insert(e, SpriteHandler::create_sprite("keys_ui/key_e", LayerType::EFFECTS,
                                                            sign(lateral) > 0 ? Anchors::LEFT : Anchors::RIGHT));

    auto& nearest_sprite = registry.sprites.get(nearest_entity);
    // Do some matrix operation
    mat4 m(1.f);
    m = glm::translate(m, vec3(sign(lateral) * vec2(-nearest_sprite.texture.get_width(), 0.f), 0.f));
    // TODO(Alex): remove this line when spritesheet has been implemented
    m = glm::scale(m, vec3(vec2(0.025f), 1.f));

    mat4 rs_inverse(1.f);
    rs_inverse = glm::rotate(rs_inverse, glm::radians(nearest_transform.rotation), vec3(0.f, 0.f, 1.f));
    rs_inverse = glm::scale(rs_inverse, vec3(nearest_transform.scale, 1.f));
    rs_inverse = glm::scale(rs_inverse, vec3(nearest_sprite.texture.get_size(), 1.f));
    // omitted anchor translation because we assume objects will not have anchor translation
    rs_inverse = glm::inverse(rs_inverse);

    const mat4 button_matrix = rs_inverse * m;

    // Insert the correct transform
    Transform button_transform_in_item = to_transform(button_matrix);
    button_transform_in_item.parent = nearest_entity;
    nearest_transform.children.push_back(e);
    registry.transforms.insert(e, button_transform_in_item);

    // logger.debug(
    //     to_transform(to_model_matrix(registry.transforms.get(e), registry.sprites.get_const_optional(e), true)));
    // logger.debug(to_transform(
    //     to_model_matrix(registry.transforms.get(nearest_entity),
    //     registry.sprites.get_const_optional(nearest_entity))));
}

std::string NearestInteractableSystem::get_system_name() {
    return "NearestInteractableSystem";
}

void NearestInteractableSystem::clear_all_nearest() {
    // Clear the nearest
    registry.nearests.for_each([](const Entity& entity, const auto&) {
        auto& transform = registry.transforms.get(entity);
        for (const auto& child : transform.children) {
            registry.remove_all_components_of(child);
        }
        transform.children.clear();
    });
    registry.nearests.clear();
}
