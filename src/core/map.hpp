#pragma once
#include <unordered_set>

#include "core/common.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"
#include "cute_tiled.h"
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
    bool h_flip;    // horizontal flip
    bool v_flip;    // vertical flip
    bool diag_flip;  // anti-diagonal flip (for 180° rotation)
};

struct Vec2Hash {
    size_t operator()(const vec2& v) const noexcept {
        return std::hash<float>{}(v.x) ^ std::hash<float>{}(v.y);
    }
};

// Note: World has (0,0) at bottom-left, Tiled has (0,0) at top-left
class Map : public Singleton<Map> {
    friend class Singleton<Map>;
    Logger logger;

    // Stores each tile of the map (I think this could be optimized)
    std::vector<TileInstance> tile_instances;

    // Stores all tilesets
    std::vector<Tileset> tilesets;

    // gonna scrap this MFER
    // GIDs of tiles marked collidable through the "collidable" property
    std::unordered_set<int> collidable_gids;

    // GIDs mapped to tile hitboxes that have the "collidable" property
    std::unordered_map<int, std::vector<AABB>> tile_hitboxes;

    // map of layer name to list of tile positions
    std::unordered_map<std::string, std::vector<vec2>> tile_storage;

    // map of layer name to list of tile GIDs
    std::vector<std::pair<std::string, std::vector<int>>> layer_data;
    int map_columns;
    int map_rows;

    cute_tiled_map_t* map;

    /**
     * @brief Returns collision status of topmpost non-zero GID tile
     *
     * @param tile_coords tile coordiantes
     */
    // bool is_tile_collidable_at(vec2 pos, ivec2 tile_coords) const;

    /**
     * @brief Populates tile instances with positions and texture regions
     */
    void init_tile_instances();

    /**
     * @brief Initialize the map and load all tilesets
     */
    void init_map();

    /**
     * @brief Reads each tileset's per-tile custom properties and fills collidable_gids
     */
    void init_collidable_set();

    /**
     * @brief Reads each tileset's per-tile collision info and fills tile_hitboxes
     */
    void init_tile_hitboxes();

    /**
     * @brief Initializes tile storage mapping layer to collidable tile positions
     */
    void init_tile_storage();

    /**
     * @brief Stores all layer tile IDs in a flattened vector
     */
    void init_layer_data();

    /**
     * @brief Loads object data from the map
     */
    void load_object_locations();

    /**
     * @brief Converts position to tile coordinates to check if tile is collidable
     *
     * @param position position in world space
     */
    // bool is_collidable_at(vec2 position);

    /**
     * @brief Loads and adds spawn zones to SpawnPointGenerator
     */
    void load_spawn_zones();

    /**
     * @brief Loads AABBs of collidable tiles as debug meshes to render
     */
    void load_tile_debug_meshes();

    /**
     * @brief Parses layers string from Tiled based on comma
     *
     * @param layers_string string in format: layer1,...,layerN
     */
    std::vector<std::string> parse_layers_from_string(const std::string& layers_string);

    /**
     * @brief Strips flip flags from highest four bits of gid
     *
     * @param gid global tile ID
     */
    int strip_flip_flags(int gid) const;

public:
    // /**
    //  * @brief Gets tile coordinates of all collidable tiles
    //  */
    // std::vector<ivec2> get_collidable_tile_coords() const;

    int get_tile_width() const;
    int get_tile_height() const;
    int get_map_width() const;
    int get_map_height() const;

    // FOR FKING INVERTING EVERYTHING
    float invert_world_y(float y) const;
    int invert_rows(int y) const;
    int invert_tile_y(int y) const;

    void initialize();

    ivec2 get_tile_coords(vec2 pos);
    vec2 get_world_coords(ivec2 tile_coords);

    /**
     * @brief Checks if position is within bounds of map
     *
     * @param position position in world space
     */
    bool in_bounds(const vec2& position);

    /**
     * @brief Checks if the hitbox's four corners collide with any tiles from position
     *
     * @param hitbox_size x and y magnitude of hitbox
     * @param position position in world space
     */
    bool is_collidable(AABB hitbox, vec2 position);

    /**
     * @brief Returns a random non-collidable position
     */
    // vec2 get_random_valid_position(vec2 hitbox_size);
    vec2 get_closest_valid_position(vec2 position);

    /**
     * @brief Returns list of all tile positions with corresponding textures
     */
    const std::vector<TileInstance>& get_tile_instances();

    /**
     * @brief Returns all valid (not collidable and not a path, house, or structure composited) tile from a layer
     *
     * @param name Name of the layer in the map.json file
     */
    std::vector<vec2> get_valid_tiles(const std::string& name);

    /**
     * @brief Returns all tiles from a layer
     *
     * @param name Name of the layer in the map.json file
     */
    std::vector<vec2>& get_all_tiles(const std::string& name);

    /**
     * @brief Returns layer name at tile location
     */
    std::string get_tile_layer(vec2 tile_coords);
};
