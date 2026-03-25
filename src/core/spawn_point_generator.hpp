#include <glm/vec2.hpp>
#include <vector>

#include "ecs/components.hpp"
#include "logger.hpp"
#include "singleton.hpp"
#include "spatial_hash.hpp"

using glm::vec2;

enum class Category { RESOURCE, CREATURE };

struct SpawnZone {
    float x, y, width, height;        // location and size of rectangle Tiled object
    int min_spacing;                  // minimum distance between entities
    std::string type;                 // name of resource or entity
    std::vector<std::string> layers;  // valid layers to spawn on
    std::vector<ivec2> cached_tiles;
    std::vector<vec2> cached_points;
    bool is_tiles_cached = false;
    bool is_points_cached = false;
};

struct ResourceZone : SpawnZone {
    float density;  // 0.0 to 1.0
};

struct CreatureZone : SpawnZone {
    int max_count;  // maximum number of entities that can spawn in this zone
    int current_count = 0;
};

// TODO(Urgent)((Leave))(Perry): Bug (?) and later improvement:
// - a enemy can spawn touching a collidable tile? have to investigate but only appeared once form e
// - this shit kind of nukes performance - can be optimized later, either through caching or reducing calculations
class SpawnPointGenerator final : public Singleton<SpawnPointGenerator> {
    friend class Singleton<SpawnPointGenerator>;
    Logger logger;

    std::vector<CreatureZone> creature_zones;
    std::vector<ResourceZone> resource_zones;

    SpatialHash spatial_hash{16.f};
    const float MIN_SPACING = 32.f;

    std::vector<CreatureZone> get_creature_zones_by_type(const std::string& type);
    std::vector<ResourceZone> get_resource_zones_by_type(const std::string& type);

    bool in_zone(const vec2& p, const SpawnZone& zone) const;

    vec2 random_annulus_point(const vec2& origin, float radius) const;

    std::vector<vec2> generate_poisson_disk(const SpawnZone& zone, const AABB& aabb, float scale, float density = 1.0,
                                            int max_count = -1);
    // std::vector<vec2> generate_random(const SpawnZone& zone, const AABB& aabb, float scale);

public:
    void initialize();

    /**
     * @brief Insert grid of points covering an AABB into the spatial hash
     */
    void insert_aabb_to_spatial_hash(const vec2& position, const AABB& aabb, float scale, float grid_spacing,
                                     SpatialHash& hash);

    /**
     * @brief Check if an AABB at a given position collides with entities in the spatial hash
     */
    bool check_aabb_collision(const vec2& position, const AABB& aabb, float scale, float spacing,
                              const SpatialHash& hash);

    /**
     * @brief Generate spawn points for given type
     */
    std::vector<vec2> generate_creature_points(const std::string& type, const AABB& aabb = AABB(), float scale = 1.f);
    std::vector<vec2> generate_resource_points(const std::string& type, const AABB& aabb = AABB(), float scale = 1.f);

    bool is_valid_spawn(vec2 pos, const SpawnZone& zone, const AABB& aabb, float scale);

    bool is_valid_layer(vec2 pos, const std::vector<std::string>& layers);

    void add_creature_zone(const CreatureZone& creature_zone);
    void add_resource_zone(const ResourceZone& resource_zone);

    std::vector<ivec2> get_valid_tiles(const SpawnZone& zone, const AABB& aabb, float scale);

    /**
     * @brief Gets a random valid spawn point for the given type
     */
    vec2 get_random_valid_position(const std::string& type, const AABB& aabb, float scale);

    SpatialHash& get_spatial_hash();
    const SpatialHash& get_spatial_hash() const;

    std::unordered_map<std::string, std::vector<ivec2>> valid_tiles_cache;

    // void build_valid_tiles_cache(const std::string& type, const AABB& aabb, float scale);
};
