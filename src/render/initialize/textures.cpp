#include "core/common.hpp"
#include "render/common.hpp"
#include "systems/render_system.hpp"

void RenderSystem::gl_load_all_textures() {
    stbi_set_flip_vertically_on_load(true); // Flips images vertically (OpenGL expects bottom-left origin)
    // For now we assume that all textures are in separate files
    // Later we have to handle spritesheets
    auto texture_root_path = texture_path(".");
    std::filesystem::path texture_directory = texture_root_path;
    logger.info(format("Loading textures from %s", texture_root_path.c_str()));

    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(texture_directory)) {
        if (std::filesystem::is_regular_file(entry)) {
            // Prevent loading any non-png files
            // Let's assume all the assets are in .png format for now
            if (entry.path().extension() != ".png") {
                logger.warn(format(
                    "Non PNG file %s appears in texture directory, skipping",
                    entry.path().c_str()));
                continue;
            }

            // Prevent loading any non vertex / fragment shaders
            auto texture_key =
                trim_path_prefix(entry.path(), texture_directory);
            // Magic: remove x last characters (whatever extension that is)
            auto extension_length = entry.path().extension().string().size();
            texture_key.erase(texture_key.end() - extension_length,
                              texture_key.end());
            auto image = Image(entry.path().string());
            auto texture = Texture(image); // Creates OpenGL texture
            gl_has_errors();

            textures[texture_key] = texture; // Stores in map
            logger.debug("Successfully loaded texture " +
                         entry.path().string());
        }
    }

    logger.info(format("Loaded %d texture(s) from %s", textures.size(),
                       texture_root_path.c_str()));
    stbi_set_flip_vertically_on_load(false);
}
