#pragma once

#include <glm/matrix.hpp>
#include <map>

#include "core/glad.hpp"
#include "core/image.hpp"
#include "glm/ext/vector_float2.hpp"

using namespace glm;

class Texture {
    vec2 size;  // Size in world
    ivec2 position;
    ivec2 tex_size;
    GLuint glid;

    ivec2 image_size;

public:
    Texture() : size(0, 0), position(0.f, 0.f), tex_size(1, 1), glid(-1), image_size(0, 0) {}

    Texture(Image& image, vec2 a_size, int min_filter, int mag_filter, int wrap_s, int wrap_t,
            ivec2 pos = ivec2(-1, -1)) :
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

        if (position == ivec2(-1, -1)) {
            position = {0, image.get_height()};
        }

        // Flip y
        position = ivec2(position.x, image_size.y - (position.y + tex_size.y));
    }

    Texture(const Texture& texture, vec2 a_size, ivec2 a_tex_size, ivec2 pos) :
        size(a_size),
        position(pos),
        tex_size(a_tex_size),
        glid(texture.get_id()),
        image_size(texture.get_img_size()) {
        // Flip y
        position = ivec2(position.x, image_size.y - (position.y + tex_size.y));
    }

    void set_id(GLuint nid) {
        glid = nid;
    }

    void set_size(vec2 a_size) {
        size = a_size;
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

    ivec2 get_img_loc() const {
        return position;
    }

    ivec2 get_tex_size() const {
        return tex_size;
    }

    ivec2 get_img_size() const {
        return image_size;
    }
};
