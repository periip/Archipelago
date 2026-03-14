#include <glm/vec2.hpp>
#include <vector>

#include "logger.hpp"
#include "singleton.hpp"

using glm::vec2;

struct SpawnZone {
    float x, y, width, height;        // location and size of rectangle Tiled object
    float density;                    // 0.0 to 1.0
    int min_spacing;                  // minimum distance between entities
    std::string category;             // "resource" or "creature"
    std::string type;                 // name of resource or entity
    std::vector<std::string> layers;  // valid layers to spawn on
};

class SpawnPointGenerator final : public Singleton<SpawnPointGenerator> {
    friend class Singleton<SpawnPointGenerator>;
    Logger logger;
    std::vector<SpawnZone> spawn_zones;

    std::vector<SpawnZone> get_spawn_zones_by_type(const std::string& type);

public:
    void initialize();

    std::vector<vec2> generate_grid(const std::string& type);

    bool is_valid_layer(vec2 pos, const std::vector<std::string>& layers);

    void add_spawn_zone(const SpawnZone& spawn_zone);
};
