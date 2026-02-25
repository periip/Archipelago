#include "utilities.hpp"

#include <glm/gtx/matrix_decompose.hpp>

#include "core/common.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"

// Used by shaders to transform vertices
glm::mat4 to_model_matrix(const Transform& transform, reference_optional<const Sprite> sprite) {
    glm::mat4 model(1.f);
    // The reason of using reference optional is to provide the possibility of having a transform without a sprite
    model = glm::translate(model, glm::vec3(transform.position, -transform.position.y));
    model = glm::rotate(model, glm::radians(transform.rotation), glm::vec3(0.f, 0.f, 1.f));
    model = glm::scale(model, glm::vec3(transform.scale, 1.f));
    if (sprite.has_value()) {
        model = glm::scale(model, glm::vec3(sprite->get().texture.get_size(), 1.f));
        model = glm::translate(model, glm::vec3(-sprite->get().anchor, 0.f));
    }
    return !transform.parent ? model
                             : to_model_matrix(registry.transforms.get(transform.parent),
                                               registry.sprites.get_const_optional(transform.parent)) *
                                   model;
}

Transform to_transform(const glm::mat4& model) {
    // https://stackoverflow.com/questions/17918033/decompose-glmmat4-into-translation-and-rotation
    glm::vec3 scale;
    glm::quat rotation;
    glm::vec3 translation;
    glm::vec3 skew;
    glm::vec4 perspective;
    glm::decompose(model, scale, rotation, translation, skew, perspective);
    rotation = glm::conjugate(rotation);
    return {vec2(translation.x, translation.y),
            std::atan2(2.f * (rotation.w * rotation.x + rotation.y * rotation.z),
                       1.f - 2 * (rotation.x * rotation.x + rotation.y * rotation.y)),
            vec2(scale.x, scale.y)};
}
