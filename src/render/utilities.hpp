#pragma once

#include "core/common.hpp"
#include "core/ecs/components.hpp"

glm::mat4 to_model_matrix(const Transform& transform, int debug = false);
void to_model_matrix(glm::mat4& model, const Transform& transform, int debug = false);
glm::mat3 to_optimized_model_matrix(const Transform& transform, int debug = false);
void to_optimized_model_matrix(glm::mat3& model, const Transform& transform, int debug = false);
void to_collision_model_matrix(mat3& model, const Transform& transform, int debug);
glm::mat3 to_collision_model_matrix(const Transform& transform, int debug = false);
Transform to_transform(const glm::mat4& model);
