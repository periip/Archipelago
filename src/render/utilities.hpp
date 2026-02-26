#pragma once

#include "core/common.hpp"
#include "core/ecs/components.hpp"

glm::mat4 to_model_matrix(const Transform& transform, reference_optional<const Sprite> sprite, int debug = false);
Transform to_transform(const glm::mat4& model);
