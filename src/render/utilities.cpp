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

// Used by shaders to transform vertices
glm::mat4 to_model_matrix(const Transform& transform, reference_optional<const Sprite> sprite, int debug) {
    glm::mat4 model(1.f);
    // The reason of using reference optional is to provide the possibility of having a transform without a sprite
    model = glm::translate(model, glm::vec3(transform.position, -transform.position.y));
    model = glm::rotate(model, glm::radians(transform.rotation), glm::vec3(0.f, 0.f, 1.f));
    model = glm::scale(model, glm::vec3(transform.scale, 1.f));
    if (sprite.has_value()) {
        model = glm::scale(model, glm::vec3(vec2(glm::compMax(sprite->get().texture.get_size())), 1.f));
        model = glm::translate(model, glm::vec3(-sprite->get().anchor, 0.f));
    }

    if (debug) {
        logger.debug("Model matrix at level %d: %s", debug, std::string(to_transform(model)));
    }

    return !transform.parent
               ? model
               : to_model_matrix(registry.transforms.get(transform.parent),
                                 registry.sprites.get_const_optional(transform.parent), sign(debug) * (debug + 1)) *
                     model;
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
}
