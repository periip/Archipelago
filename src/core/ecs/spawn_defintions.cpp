#include "spawn_defintions.hpp"

#include "core/config.hpp"
#include "core/world_init.hpp"
#include "serialization.hpp"

std::unordered_map<std::string, GroundItemSpawnDefinition> ground_item_spawn_definitions;
std::unordered_map<std::string, ResourceNodeSpawnDefinition> resource_node_spawn_definitions;
std::unordered_map<std::string, MapLocationSpawnDefinition> map_location_spawn_definitions;

namespace {
vec2 parse_vec2_compat(const nlohmann::json& j, const vec2& fallback = vec2(0.f)) {
    if (j.is_object()) {
        return {j.value("x", fallback.x), j.value("y", fallback.y)};
    }
    if (j.is_array() && j.size() >= 2) {
        return {j[0].get<float>(), j[1].get<float>()};
    }
    return fallback;
}

AABB parse_aabb_compat(const nlohmann::json& j, const AABB& fallback = AABB()) {
    if (!j.is_object()) {
        return fallback;
    }

    auto parse_corner = [&](const char* key, const vec2& corner_fallback) {
        return j.contains(key) ? parse_vec2_compat(j[key], corner_fallback) : corner_fallback;
    };

    AABB box;
    box.top_left = parse_corner("top_left", fallback.top_left);
    box.top_right = parse_corner("top_right", fallback.top_right);
    box.bottom_left = parse_corner("bottom_left", fallback.bottom_left);
    box.bottom_right = parse_corner("bottom_right", fallback.bottom_right);
    box.block_movement = j.value("block_movement", fallback.block_movement);
    box.offset = j.contains("offset") ? parse_vec2_compat(j["offset"], fallback.offset) : fallback.offset;
    return box;
}

SpawnDeathTweenType parse_death_tween_type(const std::string& value) {
    if (value == "FADE_OUT") {
        return SpawnDeathTweenType::FADE_OUT;
    }
    if (value == "SHRINK_TO_ZERO") {
        return SpawnDeathTweenType::SHRINK_TO_ZERO;
    }
    if (value == "BOUNCE") {
        return SpawnDeathTweenType::BOUNCE;
    }
    if (value == "FLOAT_POS") {
        return SpawnDeathTweenType::FLOAT_POS;
    }
    if (value == "FLOAT_AND_FADE") {
        return SpawnDeathTweenType::FLOAT_AND_FADE;
    }
    if (value == "TREE_FALL_AND_FADE") {
        return SpawnDeathTweenType::TREE_FALL_AND_FADE;
    }
    return SpawnDeathTweenType::NONE;
}

SpawnTweenTargetMode parse_tween_target_mode(const std::string& value) {
    if (value == "SPAWN_MINUS_OFFSET") {
        return SpawnTweenTargetMode::SPAWN_MINUS_OFFSET;
    }
    return SpawnTweenTargetMode::FIXED;
}
}  // namespace

void load_spawn_definitions(const std::string& path) {
    ground_item_spawn_definitions.clear();
    resource_node_spawn_definitions.clear();
    map_location_spawn_definitions.clear();

    Config cfg(path);
    const nlohmann::json data = cfg.to_json();

    if (data.contains("ground_items")) {
        for (const auto& [key, val] : data["ground_items"].items()) {
            GroundItemSpawnDefinition def;
            def.item_id = val.at("item_id").get<ItemType>();
            def.sprite = val.at("sprite").get<std::string>();
            def.variants = val.value("variants", 1);
            def.item_scale = val.value("item_scale", 1.f);
            def.drops = val.value("drops", std::vector<DropEntry>{});
            if (val.contains("sampling_aabb")) {
                def.sampling_aabb = parse_aabb_compat(val["sampling_aabb"], def.sampling_aabb);
            }
            def.sampling_scale = val.value("sampling_scale", 1.f);
            ground_item_spawn_definitions[key] = def;
        }
    }

    if (data.contains("resource_nodes")) {
        for (const auto& [key, val] : data["resource_nodes"].items()) {
            ResourceNodeSpawnDefinition def;
            def.node_id = val.at("node_id").get<ItemType>();
            def.sprite = val.at("sprite").get<std::string>();
            def.drops = val.value("drops", std::vector<DropEntry>{});
            def.health = val.at("health").get<int>();
            def.scale = val.value("scale", 1.f);
            def.variants = val.value("variants", 1);
            def.coll_mesh = val.value("coll_mesh", "");
            if (val.contains("node_aabb")) {
                def.node_aabb = parse_aabb_compat(val["node_aabb"], def.node_aabb);
            }
            if (val.contains("sampling_aabb")) {
                def.sampling_aabb = parse_aabb_compat(val["sampling_aabb"], def.sampling_aabb);
            }
            def.sampling_aabb_from_mesh = val.value("sampling_aabb_from_mesh", false);

            if (val.contains("death_tween")) {
                const auto& tween = val["death_tween"];
                def.death_tween.type = parse_death_tween_type(tween.value("type", "NONE"));
                def.death_tween.time = tween.value("time", 1000.f);
                if (tween.contains("target")) {
                    def.death_tween.target = parse_vec2_compat(tween["target"], vec2(0.f));
                }
                def.death_tween.target_mode = parse_tween_target_mode(tween.value("target_mode", "FIXED"));
                if (tween.contains("anchor")) {
                    def.death_tween.anchor = parse_vec2_compat(tween["anchor"], vec2(0.f));
                }
            }

            def.particle_type = val.value("particle_type", "");
            def.particle_probability = val.value("particle_probability", 1.f);

            resource_node_spawn_definitions[key] = std::move(def);
        }
    }

    if (data.contains("map_locations")) {
        for (const auto& [key, val] : data["map_locations"].items()) {
            MapLocationSpawnDefinition def;
            def.item_id = val.at("item_id").get<ItemType>();
            def.sprite = val.at("sprite").get<std::string>();
            def.variants = val.value("variants", 1);
            def.scale = val.value("scale", 1.f);
            if (val.contains("note_id")) {
                def.note_id = val["note_id"].get<std::string>();
            }
            map_location_spawn_definitions[key] = std::move(def);
        }
    }
}
