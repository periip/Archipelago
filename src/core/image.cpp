#define STB_IMAGE_IMPLEMENTATION
#include "core/image.hpp"

#include <cassert>
#include <string>

#include "core/common.hpp"

Logger Image::logger("ImageLoader");

int Image::get_offset(int r, int c) {
    return (rows * r + c) * channels;
}

Image::Image(std::string a_file_path) : file_path(a_file_path) {
    data = stbi_load(file_path.c_str(), &rows, &columns, &channels, 0);

    if (data == NULL) {
        logger.fatal("Cannot load image from path " + file_path);
        assert(false);
    }

    logger.debug("Loaded image from path " + file_path + " (height: " +
                 std::to_string(rows) + ", width: " + std::to_string(columns) +
                 ", channels: " + std::to_string(channels) + ")");
}

Image::~Image() {
    stbi_image_free(data);
}

Pixel Image::get_pixel(int r, int c) {
    if (!(0 <= r && r < rows && 0 <= c && c <= columns)) {
        logger.fatal("Pixel location out of bound (expect under (" +
                     std::to_string(rows) + ", " + std::to_string(columns) +
                     "), got (" + std::to_string(r) + ", " + std::to_string(c) +
                     ")");
        assert(false);
    }

    stbi_uc* pixel_uc = data + get_offset(r, c);
    return Pixel(pixel_uc[0], pixel_uc[1], pixel_uc[2],
                 channels == 4 ? pixel_uc[3] : 255);
}

stbi_uc* Image::get_raw_data() {
    return data;
}

int Image::get_width() {
    return columns;
}

int Image::get_height() {
    return rows;
}