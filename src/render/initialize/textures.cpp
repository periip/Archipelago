#include "core/common.hpp"
#include "render/common.hpp"
#include "systems/render_system.hpp"

void RenderSystem::gl_load_all_textures() {
    // For now we assume that all textures are in separate files
    // Later we have to handle spritesheets
    auto texture_root_path = texture_path("");
    std::filesystem::path const texture_directory = texture_root_path;
    logger.info(format("Loading textures from %s", texture_root_path.c_str()));

    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(texture_directory)) {
        if (std::filesystem::is_regular_file(entry)) {
            // Prevent loading any non-png files
            // Let's assume all the assets are in .png format for now
            if (entry.path().extension() != ".png" &&
                entry.path().extension() != ".json") {
                logger.warn(format(
                    "Non PNG file %s appears in texture directory, skipping",
                    entry.path().c_str()));
                continue;
            } else if (entry.path().extension() == ".json") {
                // Skip the config file
                continue;
            }

            // Prevent loading any non vertex / fragment shaders
            auto texture_key =
                trim_path_prefix(entry.path(), texture_directory);
            // Magic: remove x last characters (whatever extension that is)
            auto extension_length = entry.path().extension().string().size();
            texture_key.erase(texture_key.end() - extension_length,
                              texture_key.end());
            auto image = Image(entry.path().string(), true);

            // Attempt to load a config file if there's any
            auto config_file = texture_path(texture_key + ".json");

            // Set some default values
            auto unit_pixel = config.get<int>("unitPixel");
            // Use the "best" mipmap for minification
            auto min_filter = config.get_optional<int>("minFilter")
                                  .value_or(GL_LINEAR_MIPMAP_LINEAR);
            // To maintain pixelated, nearest is used in here
            auto mag_filter =
                config.get_optional<int>("magFilter").value_or(GL_NEAREST);
            auto wrap_s = config.get_optional<int>("wrapS").value_or(GL_REPEAT);
            auto wrap_t = config.get_optional<int>("wrapT").value_or(GL_REPEAT);
            if (std::filesystem::is_regular_file(
                    std::filesystem::path(config_file))) {
                logger.info(format("%s has its own JSON config, using it",
                                   texture_key.c_str()));
                auto sprite_config = Config(config_file);
                unit_pixel = sprite_config.get_optional<int>("unitPixel")
                                 .value_or(unit_pixel);
                min_filter = sprite_config.get_optional<int>("minFilter")
                                 .value_or(min_filter);
                mag_filter = sprite_config.get_optional<int>("magFilter")
                                 .value_or(mag_filter);
                wrap_s =
                    sprite_config.get_optional<int>("wrapS").value_or(wrap_s);
                wrap_t =
                    sprite_config.get_optional<int>("wrapT").value_or(wrap_t);
            }
            auto texture = Texture(image, unit_pixel, min_filter, mag_filter,
                                   wrap_s, wrap_t);  // Creates OpenGL texture
            gl_has_errors();

            textures[texture_key] = texture;  // Stores in map
            logger.debug("Successfully loaded texture " +
                         entry.path().string() + " with size " +
                         to_string(texture.get_size()));
        }
    }

    logger.info(format("Loaded %d texture(s) from %s", textures.size(),
                       texture_root_path.c_str()));
}
