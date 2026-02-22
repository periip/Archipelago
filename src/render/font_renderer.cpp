#include "render/font_renderer.hpp"

#include <freetype/fterrors.h>

#include "systems/render_system.hpp"

// code inspired by https://learnopengl.com/In-Practice/Text-Rendering
namespace {
Logger logger("FreeType", LoggerCategory::Render);
}

const char* FontRenderer::get_ft_error(FT_Error error) {
    const char* err_str = FT_Error_String(error);
    if (err_str) {
        return err_str;
    }
    return "error code: " + error;
}

void FontRenderer::initialize() {
    FT_Library ft;

    FT_Error error = FT_Init_FreeType(&ft);
    if (error) {
        logger.error("Could not init FreeType Library: %s", get_ft_error(error));
        return;
    }

    const std::string font_name = font_path("Antonio-Bold.ttf");

    FT_Face face;
    error = FT_New_Face(ft, font_name.c_str(), 0, &face);
    if (error) {
        logger.fatal("Could not init FreeType Library: &s", get_ft_error(error));
        return;
    } else {
        // set size to load glyphs as
        FT_Set_Pixel_Sizes(face, 0, 48);

        // disable byte-alignment restriction
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        // load first 128 characters of ASCII set
        for (unsigned char c = 0; c < 128; c++) {
            // Load character glyph

            error = FT_Load_Char(face, c, FT_LOAD_RENDER);
            if (error) {
                logger.fatal("Failed to load Glyph: %s", get_ft_error(error));
                continue;
            }

            // generate texture
            const unsigned int texture = RenderSystem::get_instance()->create_texture_from_data(
                        face->glyph->bitmap.buffer, static_cast<int>(face->glyph->bitmap.width),
                        static_cast<int>(face->glyph->bitmap.rows), GL_RED);

            // now store character for later use
            const Character character = {texture, ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
                                         ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
                                         static_cast<unsigned int>(face->glyph->advance.x)};
            Characters.insert(std::pair<char, Character>(c, character));
        }
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    FT_Done_Face(face);
    FT_Done_FreeType(ft);
}

void FontRenderer::render_text(std::string text, float x, float y, float scale, vec3 color) {
    // configure VBO for texture quads
    // Note: have to bind and initialize vbo every time due to rendering pipeline clearing it
    RenderSystem* render = RenderSystem::get_instance();
    glGenBuffers(1, &text_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, text_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, nullptr, GL_DYNAMIC_DRAW);

    // Each vertex is 4 floats
    render->bind_vertices(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);  // inPosition for text shader
    render->bind_vertices(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          2 * sizeof(float));  // inTexCoord for text shader

    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    auto program = RenderSystem::get_instance()->get_shaders().at("text");
    glUseProgram(program);

    const int width = render->get_window_width();
    const int height = render->get_window_height();
    const mat4 projection_matrix = ortho(0.0f, static_cast<float>(width), 0.0f, static_cast<float>(height));
    RenderSystem::get_instance()->bind_uniform(program, "projection", projection_matrix);

    RenderSystem::get_instance()->bind_uniform(program, "textColor", color);

    glActiveTexture(GL_TEXTURE0);

    // iterate through all characters
    std::string::const_iterator c;
    for (c = text.begin(); c != text.end(); c++) {
        const Character ch = Characters[*c];

        const float xpos = x + static_cast<float>(ch.Bearing.x) * scale;
        const float ypos = y - static_cast<float>(ch.Size.y - ch.Bearing.y) * scale;

        const float w = static_cast<float>(ch.Size.x) * scale;
        const float h = static_cast<float>(ch.Size.y) * scale;
        // update VBO for each character
        float vertices[6][4] = {
            {xpos, ypos + h, 0.0f, 0.0f}, {xpos, ypos, 0.0f, 1.0f},     {xpos + w, ypos, 1.0f, 1.0f},

            {xpos, ypos + h, 0.0f, 0.0f}, {xpos + w, ypos, 1.0f, 1.0f}, {xpos + w, ypos + h, 1.0f, 0.0f}};

        // render glyph texture over quad
        glBindTexture(GL_TEXTURE_2D, ch.Texture_ID);
        RenderSystem::get_instance()->gl_has_errors();

        // update content of VBO memory
        glBindBuffer(GL_ARRAY_BUFFER, text_vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        // render quad
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // now advance cursors for next glyph (note that advance is number of 1/64 pixels)
        x += static_cast<float>(ch.Advance >> 6) * scale;  // bitshift by 6 to get value in pixels (2^6 = 64 (divide
                                                           // amount of 1/64th pixels by 64 to get amount of pixels))
    }
    glBindTexture(GL_TEXTURE_2D, 0);
}
