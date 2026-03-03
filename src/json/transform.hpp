#pragma once

#include <nlohmann/json_fwd.hpp>

#include "core/ecs/components.hpp"
#include "glm.hpp"

using json = nlohmann::json;

void to_json(json& j, const Transform& t);

void from_json(const json& j, Transform& t);
