#include "core/common.hpp"
#include "core/config.hpp"
#include "core/glad.hpp"
#include "core/utilities.hpp"
#include "json/common.hpp"
#include "render/common.hpp"
#include "systems/render_system.hpp"

void RenderSystem::gl_load_all_textures() {
    // For now we assume that all textures are in separate files
    // Later we have to handle spritesheets
    auto texture_root_path = texture_path("");
    const std::filesystem::path texture_directory = texture_root_path;
    logger.info("Loading textures from %s", texture_root_path);

    // Set some default values
    // Use the "best" mipmap for minification
    auto default_min_filter = config.get_optional<int>("minFilter").value_or(GL_LINEAR_MIPMAP_LINEAR);
    // To maintain pixelated, nearest is used in here
    auto default_mag_filter = config.get_optional<int>("magFilter").value_or(GL_NEAREST);
    // Defaults to repeating texture to allow repeating patterns
    auto default_wrap_s = config.get_optional<int>("wrapS").value_or(GL_CLAMP_TO_EDGE);
    auto default_wrap_t = config.get_optional<int>("wrapT").value_or(GL_CLAMP_TO_EDGE);

    for (const auto& entry : std::filesystem::recursive_directory_iterator(texture_directory)) {
        if (std::filesystem::is_regular_file(entry)) {
            // Prevent loading any non-png files
            // Let's assume all the assets are in .png format for now
            if (entry.path().extension() != ".png" && entry.path().extension() != ".json") {
                logger.warn("Non PNG file %s appears in texture directory, skipping", entry.path().string());
                continue;
            } else if (entry.path().extension() == ".json") {
                // Skip the config file
                continue;
            }

            auto texture_key = trim_path_prefix(entry.path(), texture_directory);
            // Magic: remove x last characters (whatever extension that is)
            auto extension_length = entry.path().extension().string().size();
            texture_key.erase(texture_key.end() - static_cast<int64>(extension_length), texture_key.end());

            // Load the image
            auto image = Image(entry.path().string(), true);
            const float image_aspect_ratio =
                static_cast<float>(image.get_width()) / static_cast<float>(image.get_height());

            // Attempt to load a config file if there's any
            auto config_file = texture_path(texture_key + ".json");

            // Set size based on aspect ratio by default
            auto size = get_world_size(vec2(-1.f), image_aspect_ratio);
            auto min_filter = default_min_filter;
            auto mag_filter = default_mag_filter;
            auto wrap_s = default_wrap_s;
            auto wrap_t = default_wrap_t;

            if (std::filesystem::is_regular_file(std::filesystem::path(config_file))) {
                logger.info("%s has its own JSON config, using it", texture_key);
                auto sprite_config = Config(config_file);

                min_filter = sprite_config.get_optional<int>("minFilter").value_or(min_filter);
                mag_filter = sprite_config.get_optional<int>("magFilter").value_or(mag_filter);
                wrap_s = sprite_config.get_optional<int>("wrapS").value_or(wrap_s);
                wrap_t = sprite_config.get_optional<int>("wrapT").value_or(wrap_t);

                auto is_atlas = sprite_config.get_optional<bool>("atlas").value_or(false);
                auto is_animated = sprite_config.get_optional<bool>("animated").value_or(false);
                // We can ignore the size for now
                auto texture =
                    Texture(image, vec2(-1.f), min_filter, mag_filter, wrap_s, wrap_t);  // Creates OpenGL texture
                gl_has_errors();

                if (is_atlas && is_animated) {
                    logger.error("Texture %s cannot be both atlas and animated, skipping", texture_key);
                    continue;
                }

                if (is_atlas) {
                    // Process the config as atlas
                    const auto sprite_array = sprite_config.get<std::vector<SpriteAtlasObject>>("sprites");
                    for (const auto& sprite_atlas_object : sprite_array) {
                        const ivec2 sub_image_size(static_cast<int>(sprite_atlas_object.image_size.x),
                                                   static_cast<int>(sprite_atlas_object.image_size.y));
                        // Create a subtexture from source texture which defines our own capture region of the texture
                        Texture subtexture(texture, get_texture_normalized_world_size(sub_image_size), sub_image_size,
                                           sprite_atlas_object.position);
                        subtexture.set_margin(sprite_atlas_object.margin);

                        // Store the subtexture to our map
                        textures[texture_key + "/" + sprite_atlas_object.name] = subtexture;
                        logger.debug("Successfully added sprite '%s' from %s with size %s", sprite_atlas_object.name,
                                     entry.path().string(), to_string(texture.get_size()));
                    }
                    logger.debug("Successfully loaded texture %s with %d sprite(s)", entry.path().string(),
                                 sprite_array.size());
                }

                if (is_animated) {
                    const auto frame_size = sprite_config.get<ivec2>("imageSize");
                    const auto is_transposed = sprite_config.get_optional<bool>("transposed").value_or(false);
                    const auto margin = sprite_config.get_optional<vec4>("margin").value_or(vec4(0.f));
                    if (image.get_width() % frame_size.x != 0 || image.get_height() % frame_size.y != 0) {
                        logger.error("Image size of %s is not divisible by frame size, skipping", texture_key);
                        continue;
                    }
                    Texture subtexture(texture, get_texture_normalized_world_size(frame_size), frame_size, ivec2(0, 0),
                                       is_transposed);
                    subtexture.set_margin(margin);

                    textures[texture_key] = subtexture;
                    logger.debug("Successfully loaded animated texture %s with size %s and frame size %s",
                                 entry.path().string(), to_string(texture.get_size()), to_string(frame_size));
                }

                if (!is_atlas && !is_animated) {
                    // Process as custom single frame config
                    // Calculate texture size from config
                    if (sprite_config.get_optional<bool>("useImageSize").value_or(false)) {
                        size = {image.get_width(), image.get_height()};
                    } else {
                        const auto sprite_size_x = sprite_config.get_optional<float>("size", "x").value_or(-1.f);
                        const auto sprite_size_y = sprite_config.get_optional<float>("size", "y").value_or(-1.f);
                        size = get_world_size(vec2(sprite_size_x, sprite_size_y), image_aspect_ratio);
                    }
                    texture.set_size(size);
                    const auto margin = sprite_config.get_optional<vec4>("margin").value_or(vec4(0.f));
                    texture.set_margin(margin);

                    textures[texture_key] = texture;  // Stores in map
                    logger.debug("Successfully loaded texture %s with size %s", entry.path().string(),
                                 to_string(texture.get_size()));
                }
            } else {
                // Use default parameters
                const ivec2 image_size(image.get_width(), image.get_height());
                auto texture = Texture(image, get_texture_normalized_world_size(image_size), min_filter, mag_filter,
                                       wrap_s, wrap_t);  // Creates OpenGL texture
                gl_has_errors();

                textures[texture_key] = texture;  // Stores in map
                logger.debug("Successfully loaded texture %s with size %s", entry.path().string(),
                             to_string(texture.get_size()));
            }
        }
    }

    for (auto& [key, tex] : textures) {
        tex.set_path(key);
    }

    logger.info("Loaded %d texture(s) from %s", textures.size(), texture_root_path);
}

GLuint RenderSystem::create_texture_from_data(const unsigned char* data, int _width, int _height, GLenum format) {
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), _width, _height, 0, static_cast<GLint>(format),
                 GL_UNSIGNED_BYTE, data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    gl_has_errors();
    return texture;
}

vec2 RenderSystem::get_texture_normalized_world_size(const ivec2& image_size) const {
    if (image_size.x <= 0 || image_size.y <= 0) {
        return vec2(static_cast<float>(TILE_SIZE));
    }

    const float image_aspect_ratio = static_cast<float>(image_size.x) / static_cast<float>(image_size.y);
    return {static_cast<float>(TILE_SIZE), static_cast<float>(TILE_SIZE) / image_aspect_ratio};
}
