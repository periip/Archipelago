#pragma once

#include <nlohmann/json.hpp>

#include "render/common.hpp"
#include "transform.hpp"

using json = nlohmann::json;

inline void to_json(json& j, const SceneObject& obj) {
    j = json{{"spriteName", obj.sprite_name}, {"transform", obj.transform}};
}

inline void from_json(const json& j, SceneObject& obj) {
    j.at("spriteName").get_to(obj.sprite_name);
    j.at("transform").get_to(obj.transform);
}
