#pragma once

#include <cmath>
#include <glm/vec2.hpp>
#include <unordered_map>
#include <vector>

using glm::vec2;

class SpatialHash {
public:
    explicit SpatialHash(float cell_size);

    void insert(const vec2& p);

    bool has_neighbour(const vec2& p, float min_dist) const;

    void clear();

private:
    float cell_size;
    std::unordered_map<uint64_t, std::vector<vec2>> cells;

    uint64_t to_key(float x, float y) const;

    uint64_t to_key_int(int gx, int gy) const;
};
