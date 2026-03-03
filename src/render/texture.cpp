#include "texture.hpp"

#include <algorithm>
#include <cctype>

#include "core/common.hpp"
#include "systems/render_system.hpp"

namespace {
Logger logger("Texture", LoggerCategory::Render);
};

Texture::Texture() : size(0, 0), position(0, 0), base_position(0, 0), tex_size(1, 1), glid(-1), image_size(0, 0) {}

Texture::Texture(Image& image, vec2 a_size, int min_filter, int mag_filter, int wrap_s, int wrap_t, ivec2 pos) :
    transposed(false),
    size(a_size),
    position(pos),
    base_position(pos),
    tex_size(image.get_size()),
    image_size(image.get_size()),
    margin(0.f) {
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

    if (base_position == ivec2(-1, -1)) {
        base_position = {0, 0};
    }

    set_img_loc(ivec2(0, 0));
    set_aspect_ratio(tex_size);
}

Texture::Texture(const Texture& texture, vec2 a_size, ivec2 a_tex_size, ivec2 pos, bool a_transposed) :
    transposed(a_transposed),
    size(a_size),
    position(pos),
    base_position(pos),
    tex_size(a_tex_size),
    glid(texture.get_id()),
    image_size(texture.get_img_size()),
    aspect_ratio(),
    margin(0.f) {
    set_img_loc(ivec2(0, 0));
    set_aspect_ratio(tex_size);
}

void Texture::set_id(GLuint nid) {
    glid = nid;
}

void Texture::set_size(vec2 a_size) {
    size = a_size;
}

GLuint Texture::get_id() const {
    return glid;
}

float Texture::get_width() const {
    return size.x;
}

float Texture::get_height() const {
    return size.y;
}

glm::vec2 Texture::get_size() const {
    return size;
}

void Texture::set_img_loc(ivec2 pos) {
    position = ivec2(base_position.x + pos.x, image_size.y - (base_position.y + pos.y + tex_size.y));
}

bool Texture::set_img_loc(int& channel, int& frame, bool strict) {
    const int max_frames = (transposed ? image_size.y / tex_size.y : image_size.x / tex_size.x);
    const int max_channels = (transposed ? image_size.x / tex_size.x : image_size.y / tex_size.y);

    // If strict, do not allow any sorts of wrapping
    if (strict && (channel > max_channels || frame > max_frames)) {
        return false;
    }

    // In normal case, channel shouldn't be wrapped, so a warning is placed
    if (channel > max_channels) {
        logger.warn("Channel requested is larger than maximum channel (%d > %d)", channel, max_channels);
        channel = channel % max_channels;
    }
    // Frames are oftened wrapped, so no warning is placed
    frame = frame % max_frames;

    const ivec2 cell_coords = transposed ? ivec2(channel, frame) : ivec2(frame, channel);
    set_img_loc(tex_size * cell_coords);

    return true;
}

ivec2 Texture::get_img_loc() const {
    return position;
}

ivec2 Texture::get_tex_size() const {
    return tex_size;
}

ivec2 Texture::get_img_size() const {
    return image_size;
}

float Texture::get_aspect_ratio() const {
    return aspect_ratio;
}

void Texture::set_aspect_ratio(float a_ratio) {
    aspect_ratio = a_ratio;
}

void Texture::set_aspect_ratio(ivec2 a_tex_size) {
    aspect_ratio = static_cast<float>(a_tex_size.y) / static_cast<float>(a_tex_size.x);
}

void Texture::set_margin(const vec4& a_margin) {
    margin = a_margin;
}

vec4 Texture::get_margin() const {
    return margin;
}

vec4 Texture::ui_texcoords() const {
    const vec2 normalized_size = vec2(tex_size) / vec2(image_size);
    const vec2 normalized_pos = vec2(position) / vec2(image_size);
    const vec2 uv1 = vec2(normalized_pos.x, normalized_pos.y + normalized_size.y);
    const vec2 uv2 = vec2(normalized_pos.x + normalized_size.x, normalized_pos.y);
    return {uv1.x, uv1.y, uv2.x, uv2.y};
}

const Texture& Texture::get_texture_with_fallback(const std::string& texture_name) {
    const Texture& error_texture = RenderSystem::get_instance()->query_texture("error");

    // Check texture as-is
    const Texture& texture = RenderSystem::get_instance()->query_texture(texture_name);
    if (&texture != &error_texture) {
        return texture;
    }

    // Strip "icons/" if present and try base name if it's a variant
    std::string clean_name = texture_name;
    bool had_icons_prefix = false;

    if (clean_name.size() >= 6 && clean_name.substr(0, 6) == "icons/") {
        clean_name = clean_name.substr(6);
        had_icons_prefix = true;

        const Texture& stripped_texture = RenderSystem::get_instance()->query_texture(clean_name);
        if (&stripped_texture != &error_texture) {
            return stripped_texture;
        }
    }

    // Check if variant texture (ends with _NUMBER), try icons/ + base, then just base
    const size_t last_underscore = clean_name.find_last_of('_');
    if (last_underscore != std::string::npos) {
        std::string suffix = clean_name.substr(last_underscore + 1);
        // Check if suffix is all digits (it's a variant)
        if (!suffix.empty() && std::all_of(suffix.begin(), suffix.end(), ::isdigit)) {
            const std::string base_name = clean_name.substr(0, last_underscore);

            // Check icons/ + base_name ( if original didn't have icons/)
            if (!had_icons_prefix) {
                const Texture& icon_base = RenderSystem::get_instance()->query_texture("icons/" + base_name);
                if (&icon_base != &error_texture) {
                    return icon_base;
                }
            }

            // Check base name (unprefixed)
            const Texture& unprefixed_base = RenderSystem::get_instance()->query_texture(base_name);
            if (&unprefixed_base != &error_texture) {
                return unprefixed_base;
            }
        }
    }

    // Fallback to error texture
    return error_texture;
}
