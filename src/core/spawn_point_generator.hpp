#include <glm/vec2.hpp>
#include <vector>

#include "ecs/components.hpp"
#include "logger.hpp"
#include "singleton.hpp"
#include "spatial_hash.hpp"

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
    SpatialHash spatial_hash{16.f};

    std::vector<SpawnZone> get_spawn_zones_by_type(const std::string& type);

    bool in_zone(const vec2& p, const SpawnZone& zone) const;

    vec2 random_annulus_point(const vec2& origin, float radius) const;

    std::vector<vec2> generate_poisson_disk(const SpawnZone& zone, const AABB& aabb, float scale);
    std::vector<vec2> generate_random(const SpawnZone& zone, const AABB& aabb, float scale);

public:
    void initialize();

    // Generate spawn points with optional collision AABB
    // aabb = collision bounding box, scale = sprite scale applied at spawn time
    std::vector<vec2> generate_points(const std::string& type, const AABB& aabb = AABB(), float scale = 1.f);

    bool is_valid_spawn(vec2 pos, const SpawnZone& zone, const AABB& aabb, float scale);

    bool is_valid_layer(vec2 pos, const std::vector<std::string>& layers);

    void add_spawn_zone(const SpawnZone& spawn_zone);
};
