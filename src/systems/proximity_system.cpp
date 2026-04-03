#include "proximity_system.hpp"

#include "../core/player.hpp"
#include "core/common.hpp"
#include "core/ecs/item_definitions.hpp"
#include "core/ecs/registry.hpp"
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

        const mat3& model_matrix = registry.static_transforms.has(entity)
                                       ? registry.static_transforms.get(entity).model_matrix
                                       : to_optimized_model_matrix(registry.transforms.get(entity));
        const vec2 entity_position = model_matrix[2];

        const float distance_sq = distance2(g_player.transform().position, entity_position);
        const float threshold_sq = threshold * threshold;
        const bool nearby = distance_sq < threshold_sq;

        // Square the threshold for a fast calculation (no sqrt)
        if (nearby) {
            // Update nearest entity if this is the closest one so far
            bool can_be_nearest = false;
            if (registry.interactables.has(entity) && !registry.interacteds.has(entity)) {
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
                can_be_nearest = can_interact;
            }
            if (registry.resource_nodes.has(entity)) {
                can_be_nearest = true;
            }
            if (can_be_nearest && distance_sq < closest_distance) {
                closest_distance = distance_sq;
                nearest_entity = entity;
                nearest_item_world_position = entity_position;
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

void ProximitySystem::outline_nearest(const Entity& entity, const Outline outline) {
    // Since items now have differentiation between important or not, we need a check to avoid duplicated outlines
    if (!registry.outlines.has(entity)) {
        registry.outlines.insert(entity, outline);
    }
}

void ProximitySystem::update_nearest(const Entity& nearest_entity, const vec2& nearest_item_world_position) {
    if (!nearest_entity) {
        clear_all_nearest();
        return;
    }

    const bool show_interact_hint = !registry.resource_nodes.has(nearest_entity);

    // For now, I just assume that only one single nearest item will contain a UI component which indicates that it
    // can be picked up with button E. Therefore, I just use a silly method of checking the component which is very
    // inextensible
    // If lateral > 0, then player is on the right side of the item, else it is on the left side
    const float lateral = g_player.transform().position.x - nearest_item_world_position.x;
    if (registry.nearests.entities.size() && nearest_entity == registry.nearests.entities.front()) {
        if (!show_interact_hint) {
            return;
        }
        if (registry.hints.entities.size()) {
            auto& old_button_sprite = registry.sprites.get(registry.hints.entities.front());
            if (sign(old_button_sprite.anchor.x) * sign(lateral) < 0.f) {
                // No update
                return;
            }
        }
    }

    clear_all_nearest();

    registry.nearests.emplace(nearest_entity);

    // The player should not be prompted to interact while weak, since they cannot
    if (!Game::get_instance()->tutorial_goals[TutorialGoalId::RESTORE_STRENGTH].completed &&
        (!registry.npcs.has(nearest_entity) && !registry.note_items.has(nearest_entity))) {
        return;
    }

    if (!show_interact_hint) {
        // Ensure the player actually the right tool to collect this resource before showing the outline
        const ItemType* item = g_player.active_hotbar_item();
        if (!item) {
            return;
        }

        const auto& tool_def = item_definitions[*item].tool_definition;
        if (!tool_def) {
            return;
        }

        const ItemType& resource_type = registry.resource_nodes.get(nearest_entity).type;

        if (std::find(tool_def->allowed_items.begin(), tool_def->allowed_items.end(), resource_type) ==
            tool_def->allowed_items.end()) {
            return;
        }

        outline_nearest(nearest_entity, {2.f, vec4(1.f)});
        return;
    }
    outline_nearest(nearest_entity, {2.f, vec4(1.f)});

    // Create an E button
    auto e = Entity();
    registry.hints.emplace(e);
    auto e_sprite = SpriteHandler::create_sprite("keys_ui/keyboard_letters_symbols", LayerType::OBJECTS_HUD,
                                                 sign(lateral) > 0 ? Anchors::LEFT : Anchors::RIGHT);
    SpriteHandler::set_channel_of_sprite(e_sprite, 2, 4);
    registry.sprites.insert(e, e_sprite);

    auto& nearest_sprite = registry.sprites.get(nearest_entity);

    auto nearest_transform = registry.transforms.get(nearest_entity);
    auto nearest_model_matrix = to_optimized_model_matrix(nearest_transform);

    registry.transforms.emplace(
        e, vec2(nearest_model_matrix[2]) + sign(lateral) * vec2(-nearest_sprite.texture.get_width(), 0.f), 0.f,
        vec2(0.75f));
}

void ProximitySystem::clear_all_nearest() {
    // Clear the nearest
    while (registry.hints.entities.size() > 0) {
        registry.remove_all_components_of(registry.hints.entities.back());
    }
    registry.nearests.for_each([](const Entity& entity, const auto&) {
        if (registry.items.has(entity)) {
            const auto& item = registry.items.get(entity);
            // Do not remove important item outlines
            if (item_definitions[item.type].is_important) {
                return;
            }
        } else if (registry.npcs.has(entity)) {
            // NPCs are important, do not remove (constantly highlight final chest and old man)
            return;
        }
        registry.outlines.remove(entity);
    });
    registry.nearests.clear();
}

std::string ProximitySystem::get_system_name() {
    return "ProximitySystem";
}
