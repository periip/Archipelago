#pragma once

#include <nlohmann/json_fwd.hpp>

#include "render/common.hpp"

using json = nlohmann::json;

void to_json(json& j, const SceneObject& obj);

void from_json(const json& j, SceneObject& obj);
