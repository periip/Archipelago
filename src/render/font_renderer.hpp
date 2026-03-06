#pragma once

#include <ft2build.h>
#include <map>
#include <string>

#include "glad.h"
#include "render/font.hpp"
#include FT_FREETYPE_H

class FontRenderer {
    std::map<GLchar, Character> characters;
    GLuint text_vbo;

    const char* get_ft_error(FT_Error error);

public:
    /**
     * @brief Sets up FreeType and loads font texture
     */
    void initialize();

    /**
     * @brief Renders text onto game window
     *
     * @param x Window x coordinate
     * @param y Window y coordinate
     * @param scale Size of text
     * @param color Color of text
     */
    void render_text(std::string text, float x, float y, float scale, vec3 color);
};
