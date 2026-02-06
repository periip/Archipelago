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

Image::Image(std::string a_file_path, bool flip_vertically)
    : file_path(a_file_path) {
    stbi_set_flip_vertically_on_load(flip_vertically);
    data = stbi_load(file_path.c_str(), &width, &height, &channels, 4);

    if (data == NULL) {
        logger.fatal("Cannot load image from path " + file_path);
        assert(false);
    }

    logger.debug("Loaded image from path " + file_path + " (width: " +
                 std::to_string(width) + ", height: " + std::to_string(height) +
                 ", channels: " + std::to_string(channels) + ")");
    stbi_set_flip_vertically_on_load(false);
}

Image::~Image() {
    stbi_image_free(data);
}

Pixel Image::get_pixel(int w, int h) {
    if (!(0 <= w && w < width && 0 <= h && h < height)) {
        logger.fatal(format(
            "Pixel location out of bound (expect under (%d, %d), got (%d %d))",
            width, height, w, h));
        assert(false);
    }

    stbi_uc* pixel_uc = data + get_offset(w, h);
    return Pixel(pixel_uc[0], pixel_uc[1], pixel_uc[2],
                 channels == 4 ? pixel_uc[3] : 255);
}

stbi_uc* Image::get_raw_data() {
    return data;
}

int Image::get_width() {
    return width;
}

int Image::get_height() {
    return height;
}
