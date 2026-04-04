#pragma once
#include <optional>
#include <string_view>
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
    int layer;
};

struct SortableTile {
    int gid;
    ivec2 pos;
};

// GROUPED TILES HAVE TO BE CONTIGUOUS
struct SortableTileGroup {
    std::string sort_group;
    std::vector<SortableTile> tiles;
};

struct IVec2Hash {
    size_t operator()(const ivec2& v) const {
        return std::hash<int>()(v.x) ^ (std::hash<int>()(v.y) << 1);
    }
};

struct TiledObjectView {
    int id = 0;
    std::string name;
    std::string type;
    vec2 position = vec2(0.f);
    vec2 size = vec2(0.f);
    float rotation = 0.f;
    bool visible = false;
    const cute_tiled_object_t* raw = nullptr;
};

// Note: World has (0,0) at bottom-left, Tiled has (0,0) at top-left
class Map : public Singleton<Map> {
    friend class Singleton<Map>;
    Logger logger;

    std::unordered_map<std::string, vec2> object_locations;
    std::unordered_map<std::string, std::vector<vec2>> fixed_object_locations;
    // Stores each tile of the map (I think this could be optimized)
    std::vector<TileInstance> tile_instances;

    // Stores all tilesets
    std::vector<Tileset> tilesets;

    // gid of partial tiles (to exclude from get_valid_tiles)
    std::vector<int> partial_tiles;

    // GIDs mapped to tile hitboxes that have the "collidable" property
    // Note: PS, if you're using Tiled, plz make the tile hitboxes min(width, height) = 2px
    std::unordered_map<int, std::vector<AABB>> tile_hitboxes;

    // first two are gid->type, repaired_text is type->text
    std::unordered_map<int, int> repairable_tiles;
    std::unordered_map<int, int> repaired_to;

    std::unordered_map<int, Texture> repaired_tex;
    std::unordered_map<Entity, vec2> tiles_to_repair;

    std::unordered_map<std::string, Maze> mazes;

    // map of layer name to list of tile positions
    std::unordered_map<std::string, std::vector<vec2>> tile_storage;

    // map of layer name to list of tile GIDs
    std::vector<std::pair<std::string, std::vector<int>>> layer_data;
    int map_columns;
    int map_rows;

    std::unordered_map<int, std::string> sort_groups;
    int cluster_id = 0;

    cute_tiled_map_t* map;

    bool position_in_bounds(const vec2& pos, const float& left_bound, const float& right_bound, const float& up_bound,
                            const float& down_bound);

    /**
     * @brief Populates tile instances with positions and texture regions
     */
    void init_tile_instances();

    /**
     * @brief Initialize the map and load all tilesets
     */
    void init_map();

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

    void init_partial_tiles();

    /*
     *
     */
    void init_repairable_tile();

    void init_repaired_tile();

    /**
     * @brief Loads object data from the map
     */
    void load_object_locations();

    /*@brief gets the locations of objects that have a known spawn position*/
    void load_fixed_spawn_locations();

    void load_repairable_structs();

    /**
     * @brief Loads and adds spawn zones to SpawnPointGenerator
     */
    void load_spawn_zones();

    /**
     * @brief Loads AABBs of collidable tiles as debug meshes to render
     */
    void load_tile_debug_meshes();

    /**
     * @brief Loads sortable tiles from the map
     */
    void load_sortable_tiles();

    // loads repairable tiles as objects
    void load_repaired_tiles();
    void load_repairable_tiles();

    // loads maze regions
    void load_maze_tiles();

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
    int get_tile_width() const;
    int get_tile_height() const;
    int get_map_width() const;
    int get_map_height() const;

    // FOR FKING INVERTING EVERYTHING
    float invert_world_y(float y) const;
    float invert_tile_y(float y) const;
    int invert_rows(int y) const;

    void initialize();

    ivec2 get_tile_coords(vec2 pos);
    vec2 get_world_coords(ivec2 tile_coords);

    // active tracker of repairable structures
    std::unordered_map<std::string, Entity> repair_structs;

    /**
     * @brief Checks if position is within bounds of map
     *
     * @param position position in world space
     */
    bool in_bounds(const vec2& position);

    // check if player is in a certain maze
    bool in_maze(const std::string& maze_name);

    //// check if player is in a maze at all
    // bool in_maze();

    /**
     * @brief Checks if the hitbox's four corners collide with any tiles from position
     *
     * @param hitbox AABB representing the hitbox
     * @param transform transform of entity
     */
    bool is_collidable(AABB hitbox, const Transform& transform);
    bool is_collidable(AABB hitbox);

    /**
     * @brief Returns a random non-collidable position
     */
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

    bool check_partial(const vec2& tile_coords);

    vec2 get_object_location(const std::string& name);

    Maze get_maze(const std::string& name);

    std::unordered_map<std::string, std::vector<vec2>> get_fixed_spawn_locations();

    const cute_tiled_layer_t* get_object_layer(std::string_view layer_name) const;
    std::vector<TiledObjectView> get_layer_objects(std::string_view layer_name) const;

    const cute_tiled_property_t* get_object_property(const cute_tiled_object_t* object,
                                                     std::string_view property_name) const;
    std::optional<int> get_object_property_int(const cute_tiled_object_t* object, std::string_view property_name) const;
    std::optional<float> get_object_property_float(const cute_tiled_object_t* object,
                                                   std::string_view property_name) const;
    std::optional<std::string> get_object_property_string(const cute_tiled_object_t* object,
                                                          std::string_view property_name) const;
    std::optional<bool> get_object_property_bool(const cute_tiled_object_t* object,
                                                 std::string_view property_name) const;

    void reset();
    /*
     * Destructor is called to explicitly call free in tiled.
     */
    ~Map();

    // changes the repair status of a repair struct
    void update_repair_status(const std::string& struct_name, const bool repair_state);
};
