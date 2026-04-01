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

void to_json(nlohmann::json& j, const std::vector<Keyframe>& kv) {
    assert(kv.size() > 0 && "List of keyframes must not be empty");

    j = nlohmann::json::array();
    j.push_back(kv[0]);
    for (int i = 1; i < static_cast<int>(kv.size()); i++) {
        auto prev = kv[i - 1];
        auto next = kv[i];
        j.push_back(nlohmann::json::object());
        j.back()["func"] = next.func;
        j.back()["time"] = next.time;
        if (glm::distance2(prev.position, next.position) > 1e-6f) {
            j.back()["position"] = next.position;
        }
        if (glm::abs(prev.rotation - next.rotation) > 1e-3f) {
            j.back()["rotation"] = next.rotation;
        }
        if (glm::distance2(prev.scale, next.scale) > 1e-6f) {
            j.back()["position"] = next.position;
        }

        if (glm::distance2(prev.color, next.color) > 1e-6f) {
            j.back()["color"] = next.color;
        }

        if (glm::distance2(prev.rotation_anchor, next.rotation_anchor) > 1e-6f) {
            j.back()["rotation_anchor"] = next.rotation_anchor;
        }

        if (glm::distance2(prev.scale_anchor, next.scale_anchor) > 1e-6f) {
            j.back()["scale_anchor"] = next.rotation_anchor;
        }
    }
}

void from_json(const nlohmann::json& j, std::vector<Keyframe>& kv) {
    assert(j.size() > 0 && "List of keyframes in JSON file must not be empty");

    Keyframe prev;
    j.at(0).get_to(prev);
    kv.push_back(prev);
    for (int i = 1; i < static_cast<int>(j.size()); i++) {
        const Keyframe curr(j.at(i).value("time", prev.time), j.at(i).value("position", prev.position),
                            j.at(i).value("rotation", prev.rotation), j.at(i).value("scale", prev.scale),
                            j.at(i).value("color", prev.color), j.at(i).value("func", prev.func),
                            j.at(i).value("rotation_anchor", prev.rotation_anchor),
                            j.at(i).value("scale_anchor", prev.scale_anchor));
        kv.push_back(curr);
        prev = curr;
    }
}

void to_json(nlohmann::json& j, const Keyframe& kf) {
    j = json{{"func", kf.func},
             {"time", kf.time},
             {"position", kf.position},
             {"rotation", kf.rotation},
             {"scale", kf.scale},
             {"color", kf.color},
             {"rotation_anchor", kf.rotation_anchor},
             {"scale_anchor", kf.scale_anchor}};
}

void from_json(const nlohmann::json& j, Keyframe& kf) {
    assert(j.contains("time") && "Keyframe doesn't have time");
    assert(j.contains("position") && "Keyframe doesn't have position");
    assert(j.contains("rotation") && "Keyframe doesn't have rotation");
    assert(j.contains("scale") && "Keyframe doesn't have scale");
    kf = Keyframe(j.at("time"), j.at("position"), j.at("rotation"), j.at("scale"), j.value("color", vec4(1.f)),
                  j.value("func", EasingType::LINEAR), j.value("rotation_anchor", vec2(0.f)),
                  j.value("scale_anchor", vec2(0.f)));
}

void to_json(nlohmann::json& j, const StaticTransform&) {
    j = true;
}

void to_json(nlohmann::json& j, const TriangleMesh& tm) {
    j = {{"mesh_name", tm.mesh_name},
         {"texture_path", tm.texture_path},
         {"offset_x", tm.offset.x},
         {"offset_y", tm.offset.y}};
}

void from_json(const nlohmann::json& j, TriangleMesh& tm) {
    const std::string mesh_name = j.value("mesh_name", "");
    const std::string texture_path = j.value("texture_path", "");
    const vec2 offset = vec2(j.value("offset_x", 0.f), j.value("offset_y", 0.f));

    if (!mesh_name.empty() && !texture_path.empty()) {
        const Texture t = RenderSystem::get_instance()->query_texture(texture_path);
        tm = PhysicsSystem::get_instance()->get_new_coll_mesh(mesh_name, t, offset);
    } else {
        tm = TriangleMesh();
    }
}

void to_json(nlohmann::json& j, const ParticleSpawnParams& p) {
    j = nlohmann::json::object();
    if (p.direction) {
        j["direction"] = *p.direction;
    }
    if (p.offset_forward) {
        j["offset_forward"] = *p.offset_forward;
    }
    if (p.offset_forward_range) {
        j["offset_forward_range"] = *p.offset_forward_range;
    }
    if (p.offset_lateral) {
        j["offset_lateral"] = *p.offset_lateral;
    }
    if (p.offset_lateral_range) {
        j["offset_lateral_range"] = *p.offset_lateral_range;
    }
    if (p.particles_per_second) {
        j["particles_per_second"] = *p.particles_per_second;
    }
    if (p.spawn_offset) {
        j["spawn_offset"] = *p.spawn_offset;
    }
}

void from_json(const nlohmann::json& j, ParticleSpawnParams& p) {
    if (j.contains("direction")) {
        p.direction = j["direction"].get<vec2>();
    }
    if (j.contains("offset_forward")) {
        p.offset_forward = j["offset_forward"].get<float>();
    }
    if (j.contains("offset_forward_range")) {
        p.offset_forward_range = j["offset_forward_range"].get<float>();
    }
    if (j.contains("offset_lateral")) {
        p.offset_lateral = j["offset_lateral"].get<float>();
    }
    if (j.contains("offset_lateral_range")) {
        p.offset_lateral_range = j["offset_lateral_range"].get<float>();
    }
    if (j.contains("particles_per_second")) {
        p.particles_per_second = j["particles_per_second"].get<int>();
    }
    if (j.contains("spawn_offset")) {
        p.spawn_offset = j["spawn_offset"].get<vec2>();
    }
}

void to_json(nlohmann::json& j, const Texture& t) {
    j = {{"path", t.get_path()}};
}

void from_json(const nlohmann::json& j, Texture& t) {
    const std::string path = j.value("path", "error");
    t = RenderSystem::get_instance()->query_texture(path);
}

void to_json(nlohmann::json& j, const Sprite& s) {
    j = {{"layer", s.layer},       {"channel", s.channel},   {"frame", s.frame},
         {"anchor_x", s.anchor.x}, {"anchor_y", s.anchor.y}, {"texture", s.texture}};
}

void from_json(const nlohmann::json& j, Sprite& s) {
    s.layer = j.value("layer", LayerType::GROUND_OBJECTS);
    s.channel = j.value("channel", 0);
    s.frame = j.value("frame", 0);
    s.anchor = vec2(j.value("anchor_x", 0.f), j.value("anchor_y", 0.f));
    s.texture = j.value("texture", Texture());
    // logger.info("Deserialized sprite with texture path '%s', channel %d, frame %d", s.texture.get_path(), s.channel,
    // s.frame);
    SpriteHandler::set_channel_of_sprite(s, s.channel, s.frame);
}

// void to_json(nlohmann::json& j, const Maze& m) {
//     //j["entrance_direction"] = m.entrance_dir;
//     //j["exit_direction"] = m.exit_dir;
//     json maze_tiles;
//     std::vector<json> on_tiles = {};
//     std::vector<json> off_tiles = {};
//     for (const auto& [pos, state] : m.tile_state) {
//         const json tile = {{"x", pos.x}, {"y", pos.y}};
//         if (state) {
//             on_tiles.push_back(tile);
//         } else {
//             off_tiles.push_back(tile);
//         }
//     }
//     maze_tiles["on_tiles"] = on_tiles;
//     maze_tiles["off_tiles"] = off_tiles;
//     //j["maze_tiles"] = maze_tiles;
//
//     j = {{"entrance_direction", m.entrance_dir}, {"exit_direction", m.exit_dir}, {"maze_tiles", maze_tiles}};
// }
//
// void from_json(const nlohmann::json& j, Maze& m) {
//     m.entrance_dir = j.value("entrance_direction", 0);
//     m.exit_dir = j.value("exit_direction", 0);
//     m.tile_state = {};
//     if (j.contains("maze_tiles")) {
//         const json maze_tiles = j["maze_tiles"];
//         std::vector<json> on_tiles = maze_tiles.value("on_tiles", std::vector<json>{});
//         std::vector<json> off_tiles = maze_tiles.value("off_tiles", std::vector<json>{});
//         for (const json& tile : on_tiles) {
//             const float x = tile.value("x", 0.f);
//             const float y = tile.value("y", 0.f);
//             m.tile_state[vec2(x, y)] = true;
//         }
//         for (const json& tile : off_tiles) {
//             const float x = tile.value("x", 0.f);
//             const float y = tile.value("y", 0.f);
//             m.tile_state[vec2(x, y)] = false;
//         }
//     }
// }
