#pragma once

#include <nlohmann/json.hpp>

#include "render/common.hpp"
#include "transform.hpp"

using json = nlohmann::json;

inline void to_json(json& j, const SceneObject& obj) {
    j = json{{"sprite", obj.sprite}, {"transform", obj.transform}};
}

inline void from_json(const json& j, SceneObject& obj) {
    j.at("sprite").get_to(obj.sprite);
    j.at("transform").get_to(obj.transform);
}
