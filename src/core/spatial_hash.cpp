#include "spatial_hash.hpp"

SpatialHash::SpatialHash(float cell_size) : cell_size(cell_size) {}

void SpatialHash::insert(const vec2& pos) {
    cells[to_key(pos.x, pos.y)].push_back(pos);
}

bool SpatialHash::has_neighbour(const vec2& pos, float min_dist) const {
    const float min_dist_2 = min_dist * min_dist;

    // Check surrounding cells within range
    const int range = static_cast<int>(std::ceil(min_dist / cell_size));
    const int grid_x = static_cast<int>(pos.x / cell_size);
    const int grid_y = static_cast<int>(pos.y / cell_size);

    for (int y = -range; y <= range; y++) {
        for (int x = -range; x <= range; x++) {
            const uint64_t key = to_key_int(grid_x + x, grid_y + y);
            auto cell_it = cells.find(key);
            if (cell_it == cells.end()) {
                continue;
            }

            for (const auto& other : cell_it->second) {
                if (distance2(pos, other) < min_dist_2) {
                    return true;
                }
            }
        }
    }
    return false;
}

void SpatialHash::clear() {
    cells.clear();
}

uint64_t SpatialHash::to_key(float x, float y) const {
    return to_key_int(static_cast<int>(x / cell_size), static_cast<int>(y / cell_size));
}

uint64_t SpatialHash::to_key_int(int gx, int gy) const {
    return (static_cast<uint64_t>(static_cast<uint32_t>(gx)) << 32) | static_cast<uint32_t>(gy);
}
