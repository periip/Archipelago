#include "proximity_system.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/norm.hpp>

#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "core/common.hpp"
#include "render/sprite_handler.hpp"
#include "render/utilities.hpp"
#include "systems/player_control_system.hpp"

void ProximitySystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void ProximitySystem::step(float /*dt*/) {
    float closest_distance = std::numeric_limits<float>::max();
    Entity nearest_entity(0);
    vec2 nearest_item_world_position;
    registry.proximities.for_each([&](const Entity& entity, Proximity& proximity) {
        const float threshold = proximity.threshold_distance;

        assert(registry.transforms.has(entity) && "Entity with proximity has no transform.");
        const Transform& transform = registry.transforms.get(entity);
        const mat4 model_matrix = to_model_matrix(transform);
        const vec2 entity_position = model_matrix[3];

        const float distance_sq = distance2(g_player.transform().position, entity_position);
        const float threshold_sq = threshold * threshold;
        const bool nearby = distance_sq < threshold_sq;

        // Square the threshold for a fast calculation (no sqrt)
        if (nearby) {
            // Update nearest entity if this is the closest one so far
            if (registry.interactables.has(entity)) {
                const auto& interactable = registry.interactables.get(entity);
                bool can_interact = true;
                const auto& slots = g_player.equipable_slots;
                const int active_slot = PlayerControlSystem::get_instance()->get_active_slot();
                // check if the item is inside the active slot
                for (const auto& required_item : interactable.a_requisites) {
                    if (active_slot >= static_cast<int>(slots.size()) || slots[active_slot] != required_item) {
                        can_interact = false;
                        break;
                    }
                }
                if (can_interact && distance_sq < closest_distance) {
                    closest_distance = distance_sq;
                    nearest_entity = entity;
                    nearest_item_world_position = entity_position;
                }
            }
            if (registry.nearbys.has(entity)) {
                return;
            }
            registry.nearbys.emplace(entity);
            logger.info("Entity %d is nearby the player.", entity.id());
        } else {
            if (!registry.nearbys.has(entity)) {
                return;
            }
            registry.nearbys.remove(entity);
            logger.info("Entity %d is no longer nearby the player.", entity.id());
        }
    });

    update_nearest(nearest_entity, nearest_item_world_position);
}

void ProximitySystem::update_nearest(const Entity& nearest_entity, const vec2& nearest_item_world_position) {
    if (!nearest_entity) {
        clear_all_nearest();
        return;
    }

    // For now, I just assume that only one single nearest item will contain a UI component which indicates that it
    // can be picked up with button E. Therefore, I just use a silly method of checking the component which is very
    // inextensible
    // If lateral > 0, then player is on the right side of the item, else it is on the left side
    const float lateral = g_player.transform().position.x - nearest_item_world_position.x;
    if (registry.nearests.entities.size() && nearest_entity == registry.nearests.entities.front()) {
        auto& old_button_sprite = registry.sprites.get(registry.hints.entities.front());
        if (sign(old_button_sprite.anchor.x) * sign(lateral) < 0.f) {
            // No update
            return;
        }
    }

    clear_all_nearest();

    // Create an E button
    registry.nearests.emplace(nearest_entity);
    registry.outlines.insert(nearest_entity, {2.f, vec4(1.f)});
    auto e = Entity();
    registry.hints.emplace(e);
    auto e_sprite = SpriteHandler::create_sprite("keys_ui/keyboard_letters_symbols", LayerType::OBJECTS_HUD,
                                                 sign(lateral) > 0 ? Anchors::LEFT : Anchors::RIGHT);
    SpriteHandler::set_channel_of_sprite(e_sprite, 2, 4);
    registry.sprites.insert(e, e_sprite);

    auto& nearest_sprite = registry.sprites.get(nearest_entity);
    // Do some matrix operation
    mat4 m(1.f);
    m = glm::translate(m, vec3(sign(lateral) * vec2(-nearest_sprite.texture.get_width() * 0.3f, 0.f), 0.f));

    auto& nearest_transform = registry.transforms.get(nearest_entity);
    mat4 rs_inverse(1.f);
    rs_inverse = glm::rotate(rs_inverse, glm::radians(nearest_transform.rotation), vec3(0.f, 0.f, 1.f));
    rs_inverse = glm::scale(rs_inverse, vec3(nearest_transform.scale, 1.f));
    rs_inverse = glm::inverse(rs_inverse);

    const mat4 button_matrix = rs_inverse * m;

    // Insert the correct transform
    Transform button_transform_in_item = to_transform(button_matrix);
    button_transform_in_item.parent = nearest_entity;
    nearest_transform.children.push_back(e);
    registry.transforms.insert(e, button_transform_in_item);
}

void ProximitySystem::clear_all_nearest() {
    // Clear the nearest
    registry.hints.for_each(
        [](const Entity& hints_entity, const auto&) { registry.remove_all_components_of(hints_entity); });
    registry.nearests.for_each([](const Entity& entity, const auto&) { registry.outlines.remove(entity); });
    registry.nearests.clear();
}

std::string ProximitySystem::get_system_name() {
    return "ProximitySystem";
}
