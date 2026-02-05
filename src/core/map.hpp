#include "core/ecs/components.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"
#include "core/image.hpp"

class Map : public Singleton<Map> {
    friend class Singleton<Map>;
    
    Map();
    static Logger logger;
    Tile find_tile_by_color(vec3 color);
    Image map_image;

public:
    bool is_tile_walkable(vec2 position);
    Tile get_tile(vec2 position);
};