#include "texture.hpp"

#include "core/common.hpp"

namespace {
Logger logger("Texture", LoggerCategory::Render);
};

Texture::Texture() : size(0, 0), position(0.f, 0.f), tex_size(1, 1), glid(-1), image_size(0, 0) {}

Texture::Texture(Image& image, vec2 a_size, int min_filter, int mag_filter, int wrap_s, int wrap_t, ivec2 pos) :
    transposed(false),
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

Texture::Texture(const Texture& texture, vec2 a_size, ivec2 a_tex_size, ivec2 pos, bool a_transposed) :
    transposed(a_transposed),
    size(a_size),
    position(pos),
    tex_size(a_tex_size),
    glid(texture.get_id()),
    image_size(texture.get_img_size()) {
    // Flip y
    position = ivec2(position.x, image_size.y - (position.y + tex_size.y));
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
    position = vec2(pos.x, image_size.y - (pos.y + tex_size.y));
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
