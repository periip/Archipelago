#include "systems/render_system.hpp"

#include <ft2build.h>
#include <freetype/fterrors.h>

#include FT_FREETYPE_H

void RenderSystem::freetype_initialize() {
    FT_Library ft;
    auto error = FT_Init_FreeType(&ft);
    if (error) {
        logger.error("Could not init FreeType Library: %s", get_ft_error(error));
        return;
    }

    load_all_fonts();
    FT_Done_FreeType(ft);
}

bool RenderSystem::load_font(const std::string& path, const std::string& font_key) {
    FT_Face face;
    error = FT_New_Face(ft, font_name.c_str(), 0, &face);
    if (error) {
        logger.fatal("Could not init face for freetype file %s: %s", path, get_ft_error(error));
        return false;
    }
    // set size to load glyphs as
    FT_Set_Pixel_Sizes(face, 0, 48);

    // disable byte-alignment restriction
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    
    // load first 128 characters of ASCII set
    fonts[font_key].reserve(128);
    for (unsigned char c = 0; c < 128; c++) {
        // Load character glyph

        error = FT_Load_Char(face, c, FT_LOAD_RENDER);
        if (error) {
            logger.fatal("Failed to load Glyph: %s", get_ft_error(error));
            continue;
        }

        const auto texture = create_texture_from_data(
            face->glyph->bitmap.buffer, static_cast<int>(face->glyph->bitmap.width),
            static_cast<int>(face->glyph->bitmap.rows), GL_RED);
        
        // now store character for later use
        const Character character = {texture, ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
                                     ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
                                     static_cast<unsigned int>(face->glyph->advance.x)};
        fonts[font_key].push_back(character);
    }
    
    FT_Done_Face(face);
    return true;
}

void RenderSystem::load_all_fonts() {
    const auto font_root_path = font_path();
    const std::filesysttem::path font_directory = font_root_path;
    logger.info("Loading fonts from %s", font_root_path);

    for (const auto& entry : std::filesystem::recursive_directory_iterator(scenes_directory)) {
        if (std::filesystem::is_regular_file(entry)) {
            // Prevent loading any non-ttf files
            if (entry.path().extension() != ".ttf") {
                logger.warn("Non freetype file %s appears in scenes directory, skipping", entry.path().string());
                continue;
            }

            auto font_key = trim_path_prefix(entry.path(), font_directory);
            // Magic: remove 4 last characters
            scene_key.erase(font_key.end() - 4, font_key.end());

            if (load_font(entry.path.string(), font_key)) {
                logger.debug("Successfully loaded font '%s' from %s", font_key, entry.path().string());
            }
        }
    }

    logger.info("Loaded %d font(s) from %s", fonts.size(), font_root_path);
}

