#pragma once

#include <nlohmann/json.hpp>

#include "glm.hpp"
#include "render/transform.hpp"

using json = nlohmann::json;

inline void to_json(json& j, const Transform& t) {
    j = json{
        {"position", t.position}, {"scale", t.scale}, {"rotation", t.rotation}};
}

inline void from_json(const json& j, Transform& t) {
    j.at("position").get_to(t.position);
    j.at("scale").get_to(t.scale);
    j.at("rotation").get_to(t.rotation);
}