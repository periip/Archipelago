#pragma once
#include "core/common.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"
#include "cute_tiled.h"
#include "render/common.hpp"
#include "SDL.h"

struct TileTexture {
    Texture texture;
    int firstgid;
    int tilecount;
    int tileset_width;
    int tileset_height;
};

// Store the texture IDs and tile locations
struct TileInstance {
    GLuint texture_id;
    ivec2 src_pos;
    ivec2 size;
    ivec2 dst_pos;
};

class TiledMap : public Singleton<TiledMap> {
    friend class Singleton<TiledMap>;
    Logger logger;
    std::vector<TileInstance> tile_instances;

    // Stores all tilesets
    std::vector<TileTexture> tilesets;

    cute_tiled_map_t* map;
    cute_tiled_layer_t* layer;

    /**
     * @brief Populates tile instances with positions and texture regions
     */
    void prepare_tile_instances();

    /**
     * @brief Initialize the map and load all tilesets
     */
    void init_map();

public:
    void initialize();
    const std::vector<TileInstance>& get_tile_instances();
};
