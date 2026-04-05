#pragma once

#include <cmath>
#include <glm/vec2.hpp>
#include <unordered_map>
#include <vector>

#include "core/ecs/hashmap.hpp"

class Entity;
struct AABB;

class SpatialHash {
public:
    static constexpr float DEFAULT_MIN_SPACING = 64.f;  // 2 tiles

    explicit SpatialHash(float cell_size);

    void insert(const glm::vec2& p, const Entity& entity = Entity());

    bool has_neighbour(const glm::vec2& p, float min_spacing = DEFAULT_MIN_SPACING) const;

    /**
     * @brief Insert grid of points covering an AABB into the spatial hash
     */
    void insert_aabb(const glm::vec2& position, const AABB& aabb, glm::vec2 scale,
                     float min_spacing = DEFAULT_MIN_SPACING, const Entity& entity = Entity());
    void insert_aabb(const glm::vec2& position, const AABB aabb, const Entity entity);

    /**
     * @brief Remove the entity from all cells it is in.
     *
     * @param entity
     */
    void remove_aabb(const Entity& entity);

    /**
     * @brief Check if an AABB at a given position collides with entities in the spatial hash
     */
    bool check_aabb_collision(const glm::vec2& position, const AABB& aabb, float scale,
                              float min_spacing = DEFAULT_MIN_SPACING) const;

    std::vector<Entity> get_nearby_entities(const glm::vec2& pos, float min_spacing = DEFAULT_MIN_SPACING) const;
    std::vector<Entity> get_entities(const AABB& box);
    void get_entities(std::vector<Entity>& entities, const AABB& box);

    void clear();

private:
    int height, width;
    float cell_size;
    ECSHashMap<std::vector<unsigned int>> entity_to_cell;
    std::vector<std::vector<std::pair<Entity, glm::vec2>>> cells;
    // std::unordered_map<unsigned int, std::vector<unsigned int>> entity_to_cell;
    // std::unordered_map<unsigned int, std::vector<std::pair<Entity, glm::vec2>>> cells;

    unsigned int to_key(float x, float y) const;

    unsigned int to_key_int(uint16_t gx, uint16_t gy) const;
};
