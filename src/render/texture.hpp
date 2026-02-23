#pragma once

#include <glm/matrix.hpp>

#include "core/glad.hpp"
#include "core/image.hpp"

class Texture {
    glm::vec2 size;
    glm::vec2 sprite_grid_dim;
    GLuint glid;
    // TODO(Blake): Add some information to know the subspace of the image
    // TODO(Blake): Make sure these information are compatible with single sprite as well

public:
    Texture() : size(0, 0), glid(-1), sprite_grid_dim(1, 1) {}

    Texture(Image& image, vec2 a_size, int min_filter, int mag_filter, int wrap_s, int wrap_t, vec2 sgd) :
        size(a_size),
        sprite_grid_dim(sgd) {
        glGenTextures(1, &glid);
        glBindTexture(GL_TEXTURE_2D, glid);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.get_width(), image.get_height(), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                     image.get_raw_data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap_s);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap_t);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min_filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag_filter);
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    void set_id(GLuint nid) {
        glid = nid;
    }

    GLuint get_id() const {
        return glid;
    }

    float get_width() const {
        return size.x;
    }

    float get_height() const {
        return size.y;
    }

    glm::vec2 get_size() const {
        return size;
    }

    vec2 get_sprite_grid_dim() const {
        return sprite_grid_dim;
    }
};
