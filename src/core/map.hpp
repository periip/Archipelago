#pragma once

#include "core/ecs/components.hpp"
#include "core/image.hpp"
#include "core/logger.hpp"
#include "core/randomizer.hpp"
#include "core/singleton.hpp"

class Map : public Singleton<Map> {
    friend class Singleton<Map>;
    Logger logger;
    Image map_image;
    GLuint raw_map_glid;
    GLuint textured_map_glid;
    std::unordered_map<TileType, std::vector<ivec2>> tile_storage;

    Map();
    Tile find_tile_by_color(vec3 color);
    bool is_boundary(vec2 position);

public:
    void initialize();
    bool is_walkable(vec2 hitbox_size, vec2 position);
    Tile get_tile(ivec2 position);
    bool in_bounds(const vec2& vector);

    // get a position for a creature to walk to
    vec2 get_random_valid_position();

    std::vector<ivec2>& get_all_tiles(TileType type);
};
