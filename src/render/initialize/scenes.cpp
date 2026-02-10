#include "core/common.hpp"
#include "render/texture.hpp"
#include "systems/render_system.hpp"

void RenderSystem::load_all_scenes() {
    auto scenes_root_path = config_path("scenes");
    std::filesystem::path const scenes_directory = scenes_root_path;
    logger.info(format("Loading scenes from %s", scenes_root_path.c_str()));

    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(scenes_directory)) {
        if (std::filesystem::is_regular_file(entry)) {
            // Prevent loading any non-json files
            // Let's assume all the scenes are in .json format for now
            if (entry.path().extension() != ".json") {
                logger.warn(format(
                    "Non JSON file %s appears in scenes directory, skipping",
                    entry.path().c_str()));
                continue;
            }

            auto scene_key = trim_path_prefix(entry.path(), scenes_directory);
            // Magic: remove 8 last characters
            scene_key.erase(scene_key.end() - 5, scene_key.end());
            auto scene = Config(entry.path().string());

            scenes[scene_key] = scene;
            logger.debug(format("Successfully loaded scene '%s' from %s",
                                scene_key.c_str(),
                                entry.path().string().c_str()));
        }
    }

    logger.info(format("Loaded %d scenes(s) from %s", scenes.size(),
                       scenes_root_path.c_str()));
}
