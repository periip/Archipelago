#pragma once

#include <cmath>
#include <glm/vec2.hpp>
#include <unordered_map>
#include <vector>

using glm::vec2;

class Entity;
struct AABB;

class SpatialHash {
public:
    static constexpr float DEFAULT_MIN_SPACING = 32.f;  // 2 tiles

    explicit SpatialHash(float cell_size);

    void insert(const vec2& p);

    bool has_neighbour(const vec2& p, float min_spacing = DEFAULT_MIN_SPACING) const;

    /**
     * @brief Insert grid of points covering an AABB into the spatial hash
     */
    void insert_aabb(const vec2& position, const AABB& aabb, float scale, float min_spacing = DEFAULT_MIN_SPACING);
    /**
     * @brief Check if an AABB at a given position collides with entities in the spatial hash
     */
    bool check_aabb_collision(const vec2& position, const AABB& aabb, float scale,
                              float min_spacing = DEFAULT_MIN_SPACING) const;

    void insert_entity(const Entity& entity, const vec2& position);

    std::vector<Entity> get_nearby_entities(const vec2& pos, float min_spacing = DEFAULT_MIN_SPACING) const;

    void clear();

private:
    float cell_size;
    std::unordered_map<uint64_t, std::vector<vec2>> cells;
    std::unordered_map<uint64_t, std::vector<std::pair<Entity, vec2>>> entity_cells;

    uint64_t to_key(float x, float y) const;

    uint64_t to_key_int(int gx, int gy) const;
};
