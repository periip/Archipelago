#define STB_IMAGE_IMPLEMENTATION

#include "core/image.hpp"

#include <cassert>
#include <string>

#include "core/common.hpp"
#include "core/format.hpp"

Logger Image::logger("ImageLoader", LoggerCategory::Render);

int Image::get_offset(int w, int h) {
    return (width * h + w) * channels;
}

Image::Image() : data(nullptr) {}

Image::Image(const std::string& a_file_path, bool flip_vertically)
    : file_path(a_file_path) {
    stbi_set_flip_vertically_on_load(flip_vertically);
    data = std::unique_ptr<stbi_uc>(
        stbi_load(file_path.c_str(), &width, &height, &channels, 4));

    if (data == nullptr) {
        logger.fatal("Cannot load image from path " + file_path);
        assert(false);
    }

    logger.debug("Loaded image from path " + file_path + " (width: " +
                 std::to_string(width) + ", height: " + std::to_string(height) +
                 ", channels: " + std::to_string(channels) + ")");
    stbi_set_flip_vertically_on_load(false);
}

Image::~Image() {
    stbi_uc* ptr = data.release();
    if (ptr != nullptr) {
        stbi_image_free(ptr);
    } else {
        logger.warn("Image data is already null when destructing image with path " +
                    file_path);
    }
}

vec4 Image::get_pixel(int w, int h) {
    if (!(0 <= w && w < width && 0 <= h && h < height)) {
        logger.fatal(format(
            "Pixel location out of bound (expect under (%d, %d), got (%d %d))",
            width, height, w, h));
        assert(false);
    }

    stbi_uc* pixel_uc = data.get() + get_offset(w, h);
    return vec4(pixel_uc[0], pixel_uc[1], pixel_uc[2],
                channels == 4 ? pixel_uc[3] : 255);
}

stbi_uc* Image::get_raw_data() {
    return data.get();
}

int Image::get_width() {
    return width;
}

int Image::get_height() {
    return height;
}
