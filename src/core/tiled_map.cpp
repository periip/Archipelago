// NOLINT(clang-analyzer-optin.portability.UnixAPI)
#define CUTE_TILED_IMPLEMENTATION
#include "tiled_map.hpp"

#include "systems/render_system.hpp"

void TiledMap::initialize() {
    logger = Logger("TiledMap", LoggerCategory::Core);
    init_map();
    RenderSystem::get_instance()->pre_render_map(map->width * map->tilewidth, map->height * map->tileheight);
}

void TiledMap::prepare_tile_instances() {
    const cute_tiled_layer_t* temp_layer = layer;

    while (temp_layer) {
        if (!temp_layer->data) {
            temp_layer = temp_layer->next;
            continue;
        }

        for (int i = 0; i < map->height; i++) {
            for (int j = 0; j < map->width; j++) {
                const int raw_id = temp_layer->data[i * map->width + j];

                // Strip Tiled flip/rotation flags from top 3 bits
                const int tile_id = raw_id & 0x1FFFFFFF;

                if (tile_id == 0) {
                    continue;
                }

                const TileTexture* texture_to_use = nullptr;

                // Find the tileset this tile belongs to
                for (auto& tex : tilesets) {
                    if (tile_id >= tex.firstgid && tile_id < tex.firstgid + tex.tilecount) {
                        texture_to_use = &tex;
                        break;
                    }
                }

                if (!texture_to_use) {
                    continue;
                }

                const int tileset_columns = texture_to_use->tileset_width / map->tilewidth;

                const ivec2 src = {(tile_id - texture_to_use->firstgid) % tileset_columns * map->tilewidth,
                                   (tile_id - texture_to_use->firstgid) / tileset_columns * map->tileheight};

                tile_instances.push_back(TileInstance{texture_to_use->texture.get_id(), ivec2(src.x, src.y),
                                                      ivec2(map->tilewidth, map->tileheight),
                                                      ivec2(j * map->tilewidth, i * map->tileheight)});
            }
        }

        temp_layer = temp_layer->next;
    }
}

void TiledMap::init_map() {
    const std::string path = assets_path() + "map.json";
    map = cute_tiled_load_map_from_file(path.c_str(), nullptr);

    if (!map) {
        logger.error("Error loading the map");
        return;
    }

    layer = map->layers;
    cute_tiled_tileset_t* ts = map->tilesets;

    while (ts) {
        const std::string image_path(ts->image.ptr);

        Image image(assets_path() + image_path, false);

        // Create Texture from Image
        const Texture tex(image, vec2(map->tilewidth, map->tileheight), GL_NEAREST, GL_NEAREST, GL_CLAMP_TO_EDGE,
                          GL_CLAMP_TO_EDGE, ivec2(0, 0));

        tilesets.push_back(TileTexture{tex, ts->firstgid, ts->tilecount, ts->imagewidth, ts->imageheight});

        ts = ts->next;
    }

    prepare_tile_instances();
}

const std::vector<TileInstance>& TiledMap::get_tile_instances() {
    return tile_instances;
}
