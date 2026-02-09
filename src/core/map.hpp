#include "core/ecs/components.hpp"
#include "core/image.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"

class Map : public Singleton<Map> {
    friend class Singleton<Map>;
    Logger logger;
    Image map_image;
    GLuint raw_map_glid;
    GLuint textured_map_glid;

    Map();
    Tile find_tile_by_color(vec3 color);
    bool is_boundary(vec2 position);

public:
    void initialize();
    bool is_walkable(vec2 hitbox_size, vec2 position);
    Tile get_tile(ivec2 position);
};
