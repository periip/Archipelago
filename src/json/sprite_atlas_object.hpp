
#pragma once

#include <nlohmann/json.hpp>
#include <optional>

#include "glm.hpp"
#include "transform.hpp"

using json = nlohmann::json;

template <class T>
inline void to_json(json& j, const std::optional<T>& opt) {
    if (opt.has_value()) {
        j = opt.value();
    } else {
        j = nullptr;
    }
}

template <class T>
inline void from_json(const json& j, std::optional<T>& opt) {
    if (j.is_null()) {
        opt = std::nullopt;
    } else {
        opt = j.get<T>();
    }
}

inline void to_json([[maybe_unused]] json& j, [[maybe_unused]] const SpriteAtlasObject& obj) {
    j = json{{"name", obj.name},
             {"position", {{"x", obj.position.x}, {"y", obj.position.y}}},
             {"imageSize", {{"x", obj.image_size.x}, {"y", obj.image_size.y}}},
             {"size", {{"x", obj.size.x}, {"y", obj.size.y}}},
             {"margin", obj.margin}};
}

inline void from_json([[maybe_unused]] const json& j, [[maybe_unused]] SpriteAtlasObject& obj) {
    j.at("name").get_to(obj.name);
    j.at("position").get_to(obj.position);
    j.at("imageSize").get_to(obj.image_size);
    if (j.contains("margin")) {
        j.at("margin").get_to(obj.margin);
    } else {
        obj.margin = vec4(0.f);
    }
    if (j.contains("size")) {
        j.at("size").contains("x") ? j.at("size").at("x").get_to(obj.size.x) : obj.size.x = -1;
        j.at("size").contains("y") ? j.at("size").at("y").get_to(obj.size.y) : obj.size.y = -1;
    } else {
        obj.size = vec2(-1.f);
    }
}
