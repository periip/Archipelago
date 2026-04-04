#pragma once

#include <nlohmann/json_fwd.hpp>

#include "core/common.hpp"

using json = nlohmann::json;

// https://github.com/nlohmann/json/discussions/5009
namespace glm {
void to_json(json& j, const vec2& v);

void from_json(const json& j, vec2& v);

void to_json(json& j, const vec3& v);

void from_json(const json& j, vec3& v);

void to_json(json& j, const vec4& v);

void from_json(const json& j, vec4& v);

void to_json(json& j, const i16vec2& v);

void from_json(const json& j, i16vec2& v);

void to_json(json& j, const ivec2& v);

void from_json(const json& j, ivec2& v);

void to_json(json& j, const mat3& m);

void from_json(const json& j, mat3& m);
}  // namespace glm
