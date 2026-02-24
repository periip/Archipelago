#pragma once

#include <glm/matrix.hpp>
#include <map>

#include "core/glad.hpp"
#include "core/image.hpp"
#include "glm/ext/vector_float2.hpp"

using namespace glm;

class Texture {
    vec2 size;  // Size in world
    vec2 position;
    vec2 tex_size;

    GLuint glid;
    // TODO(Blake): Add some information to know the subspace of the image
    // TODO(Blake): Make sure these information are compatible with single sprite as well

    // not intended for use just for debug
    vec2 image_size;

public:
    Texture() : size(0, 0), position(0.f, 0.f), tex_size(1.f, 1.f), glid(-1), image_size(0, 0) {}

    Texture(Image& image, vec2 a_size, int min_filter, int mag_filter, int wrap_s, int wrap_t,
            vec2 pos = vec2(0.f, 0.f)) :
        size(a_size),
        position(pos),
        tex_size(image.get_size()),
        image_size(image.get_size()) {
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

    void set_size(vec2 a_size) {
        size = a_size;
    }

    void set_tex_size(vec2 a_tex_size) {
        tex_size = a_tex_size;
    }

    void set_img_loc(vec2 a_img_loc, Image& image) {
        position = vec2(a_img_loc.x, image.get_height() - (a_img_loc.y + tex_size.y));
    }

    // variant for init
    /*void set_tex_size(vec2 a_tex_size, Image& image) {
        tex_size = vec2(a_tex_size.x, image.get_height() - a_tex_size.y);
    }*/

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

    vec2 get_img_size() const {
        return image_size;
    }
};
