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

    bool in_zone(const vec2& p, const SpawnZone& zone) const;

    vec2 random_annulus_point(const vec2& origin, float radius) const;

    std::vector<vec2> generate_poisson_disk(const SpawnZone& zone, const AABB& aabb, float scale, float density = 1.0,
                                            int max_count = -1);
    // std::vector<vec2> generate_random(const SpawnZone& zone, const AABB& aabb, float scale);

    template <typename ZoneT>
    std::vector<vec2> generate_points(std::vector<ZoneT>& zones, const std::string& type, const AABB& aabb,
                                      float scale);

    std::vector<vec2> generate_shuffled_points(CreatureZone& zone, const AABB& aabb, float scale, float spacing,
                                               int max_count);

public:
    void initialize();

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
     * @param type The creature type to spawn
     * @param min_distance Minimum distance from player (0 = no check)
     * @param player_pos Player position for distance check
     */
    vec2 get_random_valid_point(const std::string& type, float min_distance = 0.f, const vec2& player_pos = vec2(0.f));

    SpatialHash& get_spatial_hash();
    const SpatialHash& get_spatial_hash() const;

    std::unordered_map<std::string, std::vector<ivec2>> valid_tiles_cache;

    // void build_valid_tiles_cache(const std::string& type, const AABB& aabb, float scale);
};
