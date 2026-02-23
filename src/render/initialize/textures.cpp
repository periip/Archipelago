#include "core/common.hpp"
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
    auto default_size_x = config.get_optional<float>("defaultSize", "x");
    auto default_size_y = config.get_optional<float>("defaultSize", "y");
    if (!default_size_x.has_value() && !default_size_y.has_value()) {
        logger.fatal("No default size provided for textures, quitting");
        assert(false);
    }
    auto default_size = vec2(default_size_x.value_or(-1.f), default_size_y.value_or(-1.f));
    // Use the "best" mipmap for minification
    auto default_min_filter = config.get_optional<int>("minFilter").value_or(GL_LINEAR_MIPMAP_LINEAR);
    // To maintain pixelated, nearest is used in here
    auto default_mag_filter = config.get_optional<int>("magFilter").value_or(GL_NEAREST);
    auto default_wrap_s = config.get_optional<int>("wrapS").value_or(GL_REPEAT);
    auto default_wrap_t = config.get_optional<int>("wrapT").value_or(GL_REPEAT);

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

            // Prevent loading any non vertex / fragment shaders
            auto texture_key = trim_path_prefix(entry.path(), texture_directory);
            // Magic: remove x last characters (whatever extension that is)
            auto extension_length = entry.path().extension().string().size();
            texture_key.erase(texture_key.end() - static_cast<int64>(extension_length), texture_key.end());
            auto image = Image(entry.path().string(), true);
            const float image_aspect_ratio =
                static_cast<float>(image.get_width()) / static_cast<float>(image.get_height());

            // Attempt to load a config file if there's any
            auto config_file = texture_path(texture_key + ".json");

            // TODO(Blake): Handle cases when it is being marked as an atlas
            // Note that the image is loaded with flip to be compatible with OpenGL, but the coordinates are extracted
            // from GIMP Difference: the (0, 0) position are different (OpenGL: bottom left, GIMP: top left)

            // Default size based on config or aspect ratio if only one dimension is provided};
            vec2 size;
            size.x = default_size.x == -1.f ? default_size.y * image_aspect_ratio : default_size.x;
            size.y = default_size.y == -1.f ? default_size.x / image_aspect_ratio : default_size.y;

            ivec2 sprite_grid_dim = vec2(1.f, 1.f);

            auto min_filter = default_min_filter;
            auto mag_filter = default_mag_filter;
            auto wrap_s = default_wrap_s;
            auto wrap_t = default_wrap_t;
            if (std::filesystem::is_regular_file(std::filesystem::path(config_file))) {
                logger.info("%s has its own JSON config, using it", texture_key);
                auto sprite_config = Config(config_file);

                // Calculate default texture size
                auto sprite_size_x = sprite_config.get_optional<float>("size", "x");
                auto sprite_size_y = sprite_config.get_optional<float>("size", "y");
                if (sprite_size_x.has_value() && sprite_size_y.has_value()) {
                    size = {sprite_size_x.value(), sprite_size_y.value()};
                } else if (sprite_size_x.has_value()) {
                    size = {sprite_size_x.value(), sprite_size_x.value() / image_aspect_ratio};
                } else if (sprite_size_y.has_value()) {
                    size = {sprite_size_y.value() * image_aspect_ratio, sprite_size_y.value()};
                }

                min_filter = sprite_config.get_optional<int>("minFilter").value_or(min_filter);
                mag_filter = sprite_config.get_optional<int>("magFilter").value_or(mag_filter);
                wrap_s = sprite_config.get_optional<int>("wrapS").value_or(wrap_s);
                wrap_t = sprite_config.get_optional<int>("wrapT").value_or(wrap_t);

                auto sg_x = sprite_config.get_optional<float>("sprite_grid", "x");
                auto sg_y = sprite_config.get_optional<float>("sprite_grid", "y");
                if (sg_x.has_value() && sg_y.has_value()) {
                    sprite_grid_dim = vec2(sg_x.value(), sg_y.value());
                }
            }
            auto texture = Texture(image, size, min_filter, mag_filter, wrap_s, wrap_t,
                                   sprite_grid_dim);  // Creates OpenGL texture
            gl_has_errors();

            textures[texture_key] = texture;  // Stores in map
            logger.debug("Successfully loaded texture %s with size %s", entry.path().string(),
                         to_string(texture.get_size()));
        }
    }

    logger.info("Loaded %d texture(s) from %s", textures.size(), texture_root_path);
}
