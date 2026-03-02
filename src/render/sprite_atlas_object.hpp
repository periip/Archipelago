#pragma once

#include <glm/matrix.hpp>
#include <optional>
#include <string>

struct SpriteAtlasObject {
    std::string name;      // Name of the sub sprite
    glm::vec2 position;    // Position on the image
    glm::vec2 image_size;  // Size of the sprite in IMAGE
    glm::vec2 size;        // Size of the sprite in WORLD
    glm::vec4 margin;      // Margin in pixels (for y-sort)
};
