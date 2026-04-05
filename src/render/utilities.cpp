#include "utilities.hpp"

#include <glm/gtx/component_wise.hpp>
#include <glm/gtx/matrix_decompose.hpp>

#include "core/common.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/logger.hpp"

namespace {
Logger logger("ModelMatrix", LoggerCategory::Render);
}

void to_model_matrix(mat4& model, const Transform& transform, int debug) {
    if (transform.parent) {
        to_model_matrix(model, registry.transforms.get(transform.parent), sign(debug) * (debug + 1));
    }

    model = glm::translate(model, glm::vec3(transform.position, 0.f));
    if (abs(transform.rotation) > 1e-4f) {
        model = glm::rotate(model, glm::radians(transform.rotation), glm::vec3(0.f, 0.f, 1.f));
    }
    model = glm::scale(model, glm::vec3(transform.scale, 1.f));

    if (debug) {
        logger.debug("Model matrix at level %d: %s", debug, std::string(to_transform(model)));
    }
}

// Used by shaders to transform vertices
glm::mat4 to_model_matrix(const Transform& transform, int debug) {
    mat4 model(1.f);
    to_model_matrix(model, transform, debug);
    return model;
}

void to_optimized_model_matrix(mat3& model, const Transform& transform, int debug) {
    if (transform.parent) {
        to_optimized_model_matrix(model, registry.transforms.get(transform.parent), sign(debug) * (debug + 1));
    }

    model = model * mat3({1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {transform.position, 1.f});
    if (abs(transform.rotation) > 1e-4f) {
        const float rad = glm::radians(transform.rotation);
        model = model * mat3({cos(rad), sin(rad), 0.f}, {-sin(rad), cos(rad), 0.f}, {0.f, 0.f, 1.f});
    }
    model = model * mat3({transform.scale.x, 0.f, 0.f}, {0.f, transform.scale.y, 0.f}, {0.f, 0.f, 1.f});

    if (debug) {
        logger.debug("Model matrix at level %d: %s", debug, glm::to_string(model));
    }
}

glm::mat3 to_optimized_model_matrix(const Transform& transform, int debug) {
    mat3 model(1.f);
    to_optimized_model_matrix(model, transform, debug);
    return model;
}

void to_collision_model_matrix(mat3& model, const Transform& transform, int debug) {
    if (transform.parent) {
        to_collision_model_matrix(model, registry.transforms.get(transform.parent), sign(debug) * (debug + 1));
    }

    model = model * mat3({1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {transform.position, 1.f});
    if (abs(transform.rotation) > 1e-4f) {
        const float rad = glm::radians(transform.rotation);
        model = model * mat3({cos(rad), sin(rad), 0.f}, {-sin(rad), cos(rad), 0.f}, {0.f, 0.f, 1.f});
    }
    model = model * mat3({abs(transform.scale.x), 0.f, 0.f}, {0.f, abs(transform.scale.y), 0.f}, {0.f, 0.f, 1.f});

    if (debug) {
        logger.debug("Model matrix at level %d: %s", debug, glm::to_string(model));
    }
}

glm::mat3 to_collision_model_matrix(const Transform& transform, int debug) {
    mat3 model(1.f);
    to_collision_model_matrix(model, transform, debug);
    return model;
}

Transform to_transform(const glm::mat4& model) {
    // https://stackoverflow.com/questions/17918033/decompose-glmmat4-into-translation-and-rotation
    glm::vec3 scale;
    glm::quat rotation;
    glm::vec3 translation;
    glm::vec3 skew;
    glm::vec4 perspective;
    const bool verdict = glm::decompose(model, scale, rotation, translation, skew, perspective);
    if (verdict) {
        const float z_rad = std::atan2(2.f * (rotation.w * rotation.z + rotation.x * rotation.y),
                                       1.f - 2.f * (rotation.y * rotation.y + rotation.z * rotation.z));
        return {vec2(translation.x, translation.y), glm::degrees(z_rad), vec2(scale.x, scale.y)};
    }
    logger.fatal("Cannot decompose the matrix into transform, quitting");
    assert(false);
    return {};
}
