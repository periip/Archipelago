#include "core/ecs/components.hpp"
#include "core/image.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"

class Map : public Singleton<Map> {
    friend class Singleton<Map>;

    Map();
    static Logger logger;
    Tile find_tile_by_color(vec3 color);
    bool is_boundary(vec2 position);
    Image map_image;

public:
    bool is_walkable(vec2 hitbox_size, vec2 position);
    Tile get_tile(ivec2 position);
};
