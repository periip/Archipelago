#pragma once

#include <nlohmann/json.hpp>

#include "core/common.hpp"
#include "json/glm.hpp"

using json = nlohmann::json;

struct SpriteVertex {
    vec3 position;
    vec2 tex_coord;
};

struct ScreenVertex {
    vec2 position;
};

inline void to_json(json& j, const SpriteVertex& v) {
    j = json{{"position", v.position}, {"texCoord", v.tex_coord}};
}

inline void from_json(const json& j, SpriteVertex& v) {
    j.at("position").get_to(v.position);
    j.at("texCoord").get_to(v.tex_coord);
}

inline void to_json(json& j, const ScreenVertex& v) {
    j = json{{"position", v.position}};
}

inline void from_json(const json& j, ScreenVertex& v) {
    j.at("position").get_to(v.position);
}
