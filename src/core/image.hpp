#pragma once

#include <string>

#include "core/logger.hpp"
#include "stb_image.h"

struct Pixel {
    stbi_uc r, g, b, a;

    Pixel(stbi_uc r = 0, stbi_uc g = 0, stbi_uc b = 0, stbi_uc a = 0)
        : r(r), g(g), b(b), a(a) {}

    operator std::string() const {
        return "(" + std::to_string(r) + ", " + std::to_string(g) + ", " +
               std::to_string(b) + ", " + std::to_string(a) + ")";
    }
};

class Image {
    static Logger logger;

    // if we load images of normal size it shouldn't overflow
    int width, height, channels;
    std::string file_path;
    stbi_uc* data;

    int get_offset(int w, int h);

public:
    Image(std::string a_file_path, bool flip_vertically = false);
    ~Image();
    Pixel get_pixel(int w, int h);
    stbi_uc* get_raw_data();
    int get_width();
    int get_height();
};
