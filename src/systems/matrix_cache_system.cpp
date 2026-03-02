#include "matrix_cache_system.hpp"

#include <string>

#include "core/ecs/registry.hpp"
#include "render/utilities.hpp"

void MatrixCacheSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void MatrixCacheSystem::step(float /*dt*/) {
    registry.transforms.for_each([&](const Entity& e, const Transform& transform) {
        registry.model_matrices.upsert(e, to_model_matrix(transform));
    });
}

std::string MatrixCacheSystem::get_system_name() {
    return "MatrixCacheSystem";
}
