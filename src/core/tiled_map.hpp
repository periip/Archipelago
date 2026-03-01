#pragma once
#include <unordered_set>

#include "core/common.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"
#include "cute_tiled.h"
#include "ecs/components.hpp"
#include "render/common.hpp"
#include "SDL.h"

// Set of tiles used within the map
struct Tileset {
    Texture texture;  // tile texture
    int firstgid;     // which global tile id tileset starts
    int tilecount;
    int tileset_width;
    int tileset_height;
};

// Store the texture IDs and tile locations
struct TileInstance {
    GLuint texture_id;
    ivec2 src_pos;  // pos within atlas
    ivec2 size;
    ivec2 dst_pos;  // pos within world space
};

class TiledMap : public Singleton<TiledMap> {
    friend class Singleton<TiledMap>;
    Logger logger;
    std::vector<TileInstance> tile_instances;
    std::vector<std::vector<TileInstance>> tile_2d_map;

    // Stores all tilesets
    std::vector<Tileset> tilesets;

    // GIDs of tiles marked collidable via custom property
    std::unordered_set<int> collidable_gids;

    int collision_layer_width = 0;
    int collision_layer_height = 0;

    cute_tiled_map_t* map = nullptr;
    cute_tiled_layer_t* layer = nullptr;

    std::vector<std::vector<int>> all_layer_data;

    bool is_tile_collidable_at(ivec2 tile_coords) const;
    /**
     * @brief Populates tile instances with positions and texture regions
     */
    void prepare_tile_instances();

    /**
     * @brief Initialize the map and load all tilesets
     */
    void init_map();

    /**
     * @brief Reads each tileset's per-tile custom properties and fills collidable_gids
     */
    void build_collidable_set();

    /**
     * @brief Returns the GID at tile-space coords, or 0 if out of bounds
     */
    int get_tile_gid(ivec2 tile_coords) const;

public:
    void initialize();

    bool is_collidable(vec2 hitbox_size, vec2 position);
    bool in_bounds(const vec2& vector);
    bool is_boundary(vec2 position);
    vec2 get_random_valid_position();

    /**
     * @brief Returns list of all tile positions with corresponding textures
     */
    const std::vector<TileInstance>& get_tile_instances();
};
