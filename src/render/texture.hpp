#pragma once

#include <glm/matrix.hpp>

#include "core/glad.hpp"
#include "core/image.hpp"
#include "glm/ext/vector_float2.hpp"

class Texture {
    bool transposed;
    vec2 size;  // Size in world
    ivec2 position;
    ivec2 base_position;
    ivec2 tex_size;
    GLuint glid;

    ivec2 image_size;
    float aspect_ratio;
    vec4 margin;
    std::string path;

public:
    Texture();

    Texture(Image& image, vec2 a_size, int min_filter, int mag_filter, int wrap_s, int wrap_t, ivec2 pos = ivec2(0, 0));

    Texture(const Texture& texture, vec2 a_size, ivec2 a_tex_size, ivec2 pos, bool a_transposed = false);

    void set_id(GLuint nid);

    void set_size(vec2 a_size);

    void set_path(const std::string& a_path);

    GLuint get_id() const;

    std::string get_path() const;

    float get_width() const;

    float get_height() const;

    glm::vec2 get_size() const;

    void shift_img_loc(ivec2 offset);

    void set_img_loc(ivec2 pos);

    bool set_img_loc(int& channel, int& frame, bool strict = false);

    ivec2 get_img_loc() const;

    ivec2 get_tex_size() const;

    ivec2 get_img_size() const;

    float get_aspect_ratio() const;

    void set_aspect_ratio(float a_ratio);

    void set_aspect_ratio(ivec2 a_tex_size);

    void set_margin(const vec4& margin);
    vec4 get_margin() const;
    vec4 ui_texcoords() const;

    // Query a texture with fallback: tries "items/" prefix first, falls back to unprefixed name
    static const Texture& get_texture_with_fallback(const std::string& texture_name);
};
