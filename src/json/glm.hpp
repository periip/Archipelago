#pragma once

#include <nlohmann/json.hpp>

#include "core/common.hpp"

using json = nlohmann::json;

// https://github.com/nlohmann/json/discussions/5009
namespace glm {
inline void to_json(json& j, const vec2& v) {
    j = json{{"x", v[0]}, {"y", v[1]}};
}

inline void from_json(const json& j, vec2& v) {
    j.at("x").get_to(v.x);
    j.at("y").get_to(v.y);
}

inline void to_json(json& j, const vec3& v) {
    j = json{{"x", v[0]}, {"y", v[1]}, {"z", v[2]}};
}

inline void from_json(const json& j, vec3& v) {
    j.at("x").get_to(v.x);
    j.at("y").get_to(v.y);
    j.at("z").get_to(v.z);
}

inline void to_json(json& j, const vec4& v) {
    j = json{{"x", v[0]}, {"y", v[1]}, {"z", v[2]}, {"w", v[3]}};
}

inline void from_json(const json& j, vec4& v) {
    j.at("x").get_to(v.x);
    j.at("y").get_to(v.y);
    j.at("z").get_to(v.z);
    j.at("w").get_to(v.w);
}

inline void to_json(json& j, const ivec2& v) {
    j = json{{"x", v[0]}, {"y", v[1]}};
}

inline void from_json(const json& j, ivec2& v) {
    j.at("x").get_to(v.x);
    j.at("y").get_to(v.y);
}
}  // namespace glm
