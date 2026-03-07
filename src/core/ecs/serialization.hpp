#pragma once

#include "../logger.hpp"
#include "components.hpp"
#include "json/glm.hpp"

inline Logger& get_serial_logger() {
    static Logger logger = Logger("Serialization", LoggerCategory::Core);
    return logger;
}

inline void to_json(nlohmann::json& j, const Entity& e) {
    j = e.id();
}

inline void from_json(const nlohmann::json& j, Entity& e) {
    if (j.is_number_unsigned()) {
        e = Entity(j.get<unsigned int>());
        return;
    }

    if (j.is_number_integer()) {
        const auto signed_id = j.get<long long>();
        if (signed_id <= 0) {
            get_serial_logger().error("Unable to parse Entity %lld: ID must be a positive integer", signed_id);
            assert(false);
            e = Entity(0);  // fallback
            return;
        }

        const auto clamped = std::min<unsigned long long>(static_cast<unsigned long long>(signed_id),
                                                          std::numeric_limits<unsigned int>::max());
        e = Entity(static_cast<unsigned int>(clamped));
        return;
    }
    get_serial_logger().error("Unable to parse Entity: JSON value is not an integer");
    assert(false);
    e = Entity(0);  // fallback
}

template <typename Enum>
typename std::enable_if<std::is_enum<Enum>::value>::type to_json(nlohmann::json& j, const Enum& e) {
    j = static_cast<typename std::underlying_type<Enum>::type>(e);
}

template <typename Enum>
typename std::enable_if<std::is_enum<Enum>::value>::type from_json(const nlohmann::json& j, Enum& e) {
    if (j.is_number_integer() || j.is_number_unsigned()) {
        const auto raw = j.get<long long>();
        // Assuming enums start at 0 and have a COUNT value as the last element
        if (raw >= 0 && raw <= static_cast<long long>(Enum::COUNT)) {
            e = static_cast<Enum>(raw);
            return;
        }
    }
    get_serial_logger().error("Unable to parse Enum: JSON value is not an integer");
    e = Enum(0);  // fallback
    assert(false);
}

// Struct serialization definitions
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Creature, type, target_position, speed, detection_radius, attack_range,
                                                attack_damage, wander_cooldown, state, ani_state, last_ani_state,
                                                is_aggro, is_triggered, last_position, stuck_timer, attack_cooldown);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Deadly, damage, allowed_items, allowed_creatures, damage_player);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Lifespan, ms);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Health, hp, max_hp);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Interactable, a_requisites);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Proximity, threshold_distance);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Collision, other);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Inventory, max_stacks, used_stacks, items);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Item, type, count);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Transform, position, rotation, scale, parent, children);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Motion, velocity);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(AABB, top_left, top_right, bottom_left, bottom_right, block_movement);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Triangle, points);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TriangleMesh, trigs);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Collider, box, mesh_bounds);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Animate, loop, timer, interval);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Footstep, sound_group_id, frequency_ms, timer_ms, volume);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MusicMemoryController, is_activated, is_completed, solve_state,
                                                solve_stage, play_sound_timer, play_sound_idx, correct_sequence,
                                                children);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MusicMemoryBlock, id);
// TODO(peyton): How to save tweens w/ function pointers?
// TODO(peyton): Load textures properly
// TODO(peyton): Load anything that isn't saved to the file properly... kill me
