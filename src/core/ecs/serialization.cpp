#include "serialization.hpp"

#include <algorithm>
#include <unordered_map>

#include "components.hpp"
#include "registry.hpp"
#include "systems/creatures/behaviour_tree_ai.hpp"

using json = nlohmann::json;

void to_json(nlohmann::json& j, const Entity& e) {
    j = e.id();
}

void to_json(nlohmann::json& j, const std::vector<Entity>& ev) {
    j = nlohmann::json::array();
    for (const auto& e : ev) {
        if (registry.saveables.has(e)) {
            j.push_back(e.id());
        }
    }
}

void from_json(const nlohmann::json& j, Entity& e) {
    unsigned int old_id = 0;
    if (j.is_number_unsigned()) {
        old_id = j.get<unsigned int>();
    } else if (j.is_number_integer()) {
        const auto signed_id = j.get<int64>();
        if (signed_id < 0) {
            get_serial_logger().error("Unable to parse Entity %lld: ID must be a positive integer", signed_id);
            assert(false);
            e = Entity(0);  // fallback
            return;
        }

        const auto clamped = std::min<uint64>(static_cast<uint64>(signed_id), std::numeric_limits<unsigned int>::max());
        old_id = static_cast<unsigned int>(clamped);
    } else {
        get_serial_logger().error("Unable to parse Entity: JSON value is not an integer");
        assert(false);
        e = Entity(0);  // fallback
        return;
    }

    if (old_id == 0) {
        e = Entity(0);
        return;
    }

    // If we are currently loading and have a mapping, use it
    if (g_load_id_map) {
        if (g_load_id_map->count(old_id)) {
            e = (*g_load_id_map)[old_id];
        } else {
            get_serial_logger().error(
                "Entity ID %u was not found in the load mapping. An entity reference was serialized but the entity "
                "itself was not saved (missing Saveable component?).",
                old_id);
            assert(false);
            e = Entity(0);  // fallback
        }
    } else {
        // Not in a loading context with ID mapping
        assert(false);
        e = Entity(old_id);  // fallback
    }
}

void from_json(const nlohmann::json& j, ItemDefinition& def) {
    def.clean_name = j.value("clean_name", "");
    def.is_placeable = j.value("is_placeable", false);
    def.is_equipable = j.value("is_equipable", false);
    def.is_resource_node = j.value("is_resource_node", false);
    def.contact_damage = j.value("contact_damage", 0);
    def.is_consumable = j.value("is_consumable", false);
    if (j.contains("consume_config")) {
        const auto& cj = j["consume_config"];
        def.consume_config.hunger = cj.value("hunger", 0);
        def.consume_config.thirst = cj.value("thirst", 0);
        def.consume_config.hp = cj.value("hp", 0);
    } else {
        def.consume_config = ConsumeConfig();
    }
    def.tooltip = j.value("tooltip", "");
    def.max_stack = static_cast<int>(j.value("max_stack", MAX_STACK));

    if (j.contains("tool_definition")) {
        const auto& tj = j["tool_definition"];

        std::vector<ItemType> allowed_items;
        for (const auto& i : tj.value("allowed_items", std::vector<std::string>{})) {
            allowed_items.push_back(nlohmann::json(i).get<ItemType>());
        }

        std::vector<CreatureType> allowed_creatures;
        for (const auto& c : tj.value("allowed_creatures", std::vector<std::string>{})) {
            if (c == "MAX_CREATURES") {
                allowed_creatures = {"COUNT"};
                break;
            } else {
                allowed_creatures.push_back(nlohmann::json(c).get<CreatureType>());
            }
        }

        def.tool_definition =
            std::make_unique<ToolDefinition>(tj.value("damage", 0), tj.value("range", 0.f),
                                             tj.value("cooldown_ms", 0.f), allowed_items, allowed_creatures);
    } else {
        def.tool_definition.reset();
    }

    if (j.contains("recipe")) {
        def.recipe.clear();
        for (const auto& r : j["recipe"]) {
            def.recipe.emplace_back(r["item"].get<ItemType>(), r["quantity"].get<int>());
        }
    }
}

void from_json(const nlohmann::json& j, CreatureDefinition& def) {
    def.name = j.value("name", "Unknown");
    def.behavior = j.value("behavior", CreatureBehavior::PASSIVE);
    def.health = j.value("health", 1);
    def.damage = j.value("damage", 0);
    def.range = j.value("range", 1.f);
    def.speed = j.value("speed", 0);
    def.scale = j.value("scale", 1.f);
    def.anim_interval = j.value("anim_interval", 100.f);
    def.spawn_time = j.value("spawn_time", std::vector<TimeOfDay>{});

    if (j.contains("aabb")) {
        const auto& aabb_j = j["aabb"];
        const float half_height = aabb_j.value("half_height", 0.f);
        const float half_width = aabb_j.value("half_width", 0.f);
        const float offset_x = aabb_j.value("offset_x", 0.f);
        const float offset_y = aabb_j.value("offset_y", 0.f);
        def.aabb = AABB(half_height, half_height, half_width, half_width, {offset_x, offset_y});
    }

    def.mesh_bounds = j.value<std::unordered_map<CollisionType, TriangleMesh>>("mesh_bounds", {});

    if (j.contains("drops")) {
        def.drops.clear();
        for (const auto& d : j["drops"]) {
            def.drops.push_back(
                {d["item"].get<ItemType>(), d.value("min", 1), d.value("max", 1), d.value("chance", 1.0f)});
        }
    }

    const std::string ai_type = j.value("ai_type", "");
    if (j.contains("ai_params")) {
        const auto& params = j["ai_params"];
        if (ai_type == "passive") {
            def.ai_update = make_passive_tree(params.value("flee_radius", 0.f));
        } else if (ai_type == "passive_2") {
            def.ai_update = make_passive_2_tree(params.value("flee_radius", 0.f));
        } else if (ai_type == "neutral") {
            def.ai_update = make_neutral_tree(params.value("attack_radius", 0.f));
        } else if (ai_type == "chase_attack") {
            def.ai_update =
                make_chase_attack_tree(params.value("detection_radius", 0.f), params.value("attack_radius", 0.f));
        } else if (ai_type == "mimic") {
            def.ai_update = make_mimic_tree(params.value("trigger_radius", 0.f), params.value("attack_radius", 0.f));
        }
    }

    if (ai_type == "stay_still_for_me") {
        def.ai_update = make_stay_still_tree();
    }

    const std::string prefix = j.value("texture_prefix", "");

    // Convert behavior enum to lowercase string for the folder path
    std::string path_part = nlohmann::json(def.behavior).get<std::string>();
    std::transform(path_part.begin(), path_part.end(), path_part.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    const std::string base_path = "creatures/" + path_part + "/" + prefix + "/";
    const int default_frames = j.value("frame_count", 4);

    if (j.contains("texture_rows")) {
        // Data-driven path: each animation state defined explicitly in JSON
        for (const auto& [state_str, info] : j["texture_rows"].items()) {
            const CreatureState state = nlohmann::json(state_str).get<CreatureState>();
            const std::string tex_path = info.contains("path") ? info.value("path", "") : base_path + prefix;
            const int row = info.value("row", 0);
            const int frames = info.value("frames", default_frames);
            def.textures[state] = {tex_path, row, frames};
        }
    } else {
        // Fallback: old strip-based path (single row, filename = animation name)
        def.textures[CreatureState::IDLE] = {base_path + "idle", 0, default_frames};
        def.textures[CreatureState::WALK] = {base_path + "walk", 0, default_frames};

        if (def.behavior == CreatureBehavior::NEUTRAL || def.behavior == CreatureBehavior::HOSTILE) {
            def.textures[CreatureState::ATTACK] = {base_path + "attack", 0, default_frames};
        }
    }
}

void from_json(const nlohmann::json& j, ParticleDefinition& def) {
    def.type = j.value("type", "");
    def.generator_type = j.value("generator_type", "stream");
    def.generator_lifetime = j.value("generator_lifetime", 0.f);
    def.lifetime = j.value("lifetime", 0.f);
    def.particles_per_second = j.value("particles_per_second", 0);
    def.start_time = j.value("start_time", 0.f);
    def.spawn_time_range = j.value("spawn_time_range", 0.f);

    def.speed = j.value("speed", 0.f);
    def.speed_range = j.value("speed_range", 0.f);
    def.direction_range = j.value("direction_range", 0.f);
    def.direction = j.value("direction", vec2(0.f, -1.f));
    def.acceleration = j.value("acceleration", vec2(0.f, 0.f));
    def.spawn_offset = j.value("spawn_offset", vec2(0.f, 0.f));
    def.spawn_offset_range = j.value("spawn_offset_range", vec2(0.f, 0.f));

    def.angular_speed = j.value("angular_speed", 0.f);
    def.angular_speed_range = j.value("angular_speed_range", 0.f);
    def.angular_start_range = j.value("angular_start_range", 0.f);

    def.scaling_speed = j.value("scaling_speed", 0.f);
    def.scaling_speed_range = j.value("scaling_speed_range", 0.f);
    def.scaling_start_range = j.value("scaling_start_range", 0.f);

    def.wobble_width = j.value("wobble_width", 0.f);
    def.wobble_speed = j.value("wobble_speed", 0.f);

    def.flicker_on_time = j.value("flicker_on_time", 0.f);
    def.flicker_off_time = j.value("flicker_off_time", 0.f);
    def.opacity = j.value("opacity", 1.f);
    def.scale = j.value("scale", 1.f);

    if (j.contains("end_tween")) {
        const auto& ej = j["end_tween"];
        def.end_tween.type = ej.value("type", "");
        def.end_tween.duration = ej.value("duration", 0.f);
    }

    if (j.contains("variants")) {
        const auto& vj = j["variants"];
        def.variants.channel_range = vj.value("channel_range", 0);
        def.variants.frame_range = vj.value("frame_range", 0);
    }
}
