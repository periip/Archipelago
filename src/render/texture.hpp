#pragma once

#include <glm/matrix.hpp>
#include <map>

#include "core/glad.hpp"
#include "core/image.hpp"
#include "glm/ext/vector_float2.hpp"
#include "render/sprite_atlas_object.hpp"

using namespace glm;

class Texture {
    vec2 size;

    vec2 position;
    vec2 tex_size;  // Subspace size

    GLuint glid;
    // TODO(Blake): Add some information to know the subspace of the image
    // TODO(Blake): Make sure these information are compatible with single sprite as well

public:
    Texture() : size(0, 0), position(0.f, 0.f), tex_size(1.f, 1.f), glid(-1) {}

    Texture(Image& image, vec2 a_size, int min_filter, int mag_filter, int wrap_s, int wrap_t,
            vec2 pos = vec2(0.f, 0.f), vec2 ts = vec2(0.f, 0.f)) :
        size(a_size),
        position(pos) {
        // treat 0.f,0.f as fail fallback
        if (ts == vec2(0.f,0.f)) {
            tex_size = a_size;
        } else {
            tex_size = ts;
        }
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

    vec2 get_img_loc() const {
        return position;
    }

    vec2 get_tex_size() const {
        return tex_size;
    }
};
