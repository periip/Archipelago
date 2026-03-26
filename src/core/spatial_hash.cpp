#include "spatial_hash.hpp"

#include "ecs/components.hpp"
#include "ecs/entity.hpp"

SpatialHash::SpatialHash(float cell_size) : cell_size(cell_size) {}

void SpatialHash::insert(const vec2& pos) {
    cells[to_key(pos.x, pos.y)].push_back(pos);
}

bool SpatialHash::has_neighbour(const vec2& pos, float min_spacing) const {
    const float min_dist_2 = min_spacing * min_spacing;

    // Check surrounding cells within range
    const int range = static_cast<int>(std::ceil(min_spacing / cell_size));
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

void SpatialHash::insert_aabb(const vec2& position, const AABB& aabb, float scale, float min_spacing) {
    const vec2 top_left = position + aabb.top_left * scale;
    const vec2 bottom_right = position + aabb.bottom_right * scale;
    const float min_x = std::min(top_left.x, bottom_right.x);
    const float max_x = std::max(top_left.x, bottom_right.x);
    const float min_y = std::min(top_left.y, bottom_right.y);
    const float max_y = std::max(top_left.y, bottom_right.y);

    const int steps_x = static_cast<int>((max_x - min_x) / min_spacing) + 1;
    const int steps_y = static_cast<int>((max_y - min_y) / min_spacing) + 1;

    for (int i = 0; i < steps_x; i++) {
        for (int j = 0; j < steps_y; j++) {
            const float x = min_x + static_cast<float>(i) * min_spacing;
            const float y = min_y + static_cast<float>(j) * min_spacing;
            insert({x, y});
        }
    }
}

bool SpatialHash::check_aabb_collision(const vec2& position, const AABB& aabb, float scale, float min_spacing) const {
    const vec2 top_left = position + aabb.top_left * scale;
    const vec2 bottom_right = position + aabb.bottom_right * scale;
    const float min_x = std::min(top_left.x, bottom_right.x);
    const float max_x = std::max(top_left.x, bottom_right.x);
    const float min_y = std::min(top_left.y, bottom_right.y);
    const float max_y = std::max(top_left.y, bottom_right.y);
    const int steps_x = static_cast<int>((max_x - min_x) / min_spacing) + 1;
    const int steps_y = static_cast<int>((max_y - min_y) / min_spacing) + 1;

    for (int i = 0; i < steps_x; i++) {
        for (int j = 0; j < steps_y; j++) {
            if (has_neighbour(
                    {min_x + static_cast<float>(i) * min_spacing, min_y + static_cast<float>(j) * min_spacing},
                    min_spacing)) {
                return true;
            }
        }
    }
    return false;
}

void SpatialHash::clear() {
    cells.clear();
    entity_cells.clear();
}

void SpatialHash::insert_entity(const Entity& entity, const vec2& position) {
    entity_cells[to_key(position.x, position.y)].push_back({entity, position});
}

std::vector<Entity> SpatialHash::get_nearby_entities(const vec2& pos, float min_spacing) const {
    const float min_dist_2 = min_spacing * min_spacing;
    std::vector<Entity> nearby;
    const int range = static_cast<int>(std::ceil(min_spacing / cell_size));
    const int grid_x = static_cast<int>(pos.x / cell_size);
    const int grid_y = static_cast<int>(pos.y / cell_size);

    for (int y = -range; y <= range; y++) {
        for (int x = -range; x <= range; x++) {
            const uint64_t key = to_key_int(grid_x + x, grid_y + y);
            auto cell_it = entity_cells.find(key);
            if (cell_it == entity_cells.end()) {
                continue;
            }

            for (const auto& [entity, other_pos] : cell_it->second) {
                if (distance2(pos, other_pos) < min_dist_2) {
                    nearby.push_back(entity);
                }
            }
        }
    }
    return nearby;
}

uint64_t SpatialHash::to_key(float x, float y) const {
    return to_key_int(static_cast<int>(x / cell_size), static_cast<int>(y / cell_size));
}

uint64_t SpatialHash::to_key_int(int gx, int gy) const {
    return (static_cast<uint64_t>(static_cast<uint32_t>(gx)) << 32) | static_cast<uint32_t>(gy);
}
