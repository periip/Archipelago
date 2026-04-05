#include "spatial_hash.hpp"

#include <unordered_set>

#include "ecs/components.hpp"
#include "ecs/entity.hpp"

using glm::vec2;

// Lowk I don't wanna do this but for the sake of optimization and not modify the code too much I have...
SpatialHash::SpatialHash(float cell_size) :
    cell_size(cell_size),
    height(std::ceil(6400 / cell_size)),
    width(std::ceil(10000 / cell_size)),
    cells(static_cast<size_t>(height) * width) {}

void SpatialHash::insert(const vec2& pos, const Entity& entity) {
    cells[to_key(pos.x, pos.y)].emplace_back(entity, pos);
    entity_to_cell[entity.id()].push_back(to_key(pos.x, pos.y));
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
            auto cell_it = cells[key];

            for (const auto& [entity, other] : cell_it) {
                if (distance2(pos, other) < min_dist_2) {
                    return true;
                }
            }
        }
    }
    return false;
}

void SpatialHash::insert_aabb(const vec2& position, const AABB& aabb, vec2 scale, float min_spacing,
                              const Entity& entity) {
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
            insert({x, y}, entity);
        }
    }
}

void SpatialHash::insert_aabb(const vec2& /*position*/, const AABB box, const Entity entity) {
    const int min_x = std::max(static_cast<int>(box.top_left.x / cell_size), 0);
    const int max_x = std::min(static_cast<int>(box.bottom_right.x / cell_size) + 1, width - 1);
    const int min_y = std::max(static_cast<int>(box.bottom_right.y / cell_size), 0);
    const int max_y = std::min(static_cast<int>(box.top_left.y / cell_size) + 1, height - 1);
    assert(min_x <= max_x && min_y <= max_y);
    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            insert(vec2(static_cast<float>(x) * cell_size, static_cast<float>(y) * cell_size), entity);
        }
    }
}

void SpatialHash::remove_aabb(const Entity& entity) {
    // Obtain the list of cells the entity is in
    for (const auto& cell_key : entity_to_cell[entity.id()]) {
        // Assume the entity is small, then the entity should only be in at most 4 cells and each cell shouldn't have
        // too much entities, so linear search should be fine
        auto& cell_entities = cells[cell_key];
        auto cell_it = std::find_if(cell_entities.begin(), cell_entities.end(),
                                    [&](const std::pair<Entity, vec2>& pair) { return pair.first == entity; });
        assert(cell_it != cell_entities.end() && "Entity not found in the cell it was supposed to be in");
        cell_entities.erase(cell_it);
    }

    // Cleanup the mapping
    entity_to_cell.erase(entity.id());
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
    for (auto& cell : cells) {
        cell.clear();
    }
    entity_to_cell.clear();
}

std::vector<Entity> SpatialHash::get_nearby_entities(const vec2& pos, float min_spacing) const {
    const float min_dist_2 = min_spacing * min_spacing;
    std::vector<Entity> nearby;
    const int range = static_cast<int>(std::ceil(min_spacing / cell_size));
    const int grid_x = static_cast<int>(pos.x / cell_size);
    const int grid_y = static_cast<int>(pos.y / cell_size);

    for (int y = -range; y <= range; y++) {
        for (int x = -range; x <= range; x++) {
            const auto key = to_key_int(grid_x + x, grid_y + y);

            for (const auto& [entity, other_pos] : cells[key]) {
                if (distance2(pos, other_pos) < min_dist_2) {
                    nearby.push_back(entity);
                }
            }
        }
    }
    return nearby;
}

void SpatialHash::get_entities(std::vector<Entity>& entities, const AABB& box) {
    static std::unordered_set<Entity> pushed_entities;

    pushed_entities.clear();

    const int min_x = std::max(static_cast<int>(box.top_left.x / cell_size) - 1, 0);
    const int max_x = std::min(static_cast<int>(box.bottom_right.x / cell_size) + 1, width - 1);
    const int min_y = std::max(static_cast<int>(box.bottom_right.y / cell_size) - 1, 0);
    const int max_y = std::min(static_cast<int>(box.top_left.y / cell_size) + 1, height - 1);
    assert(min_x <= max_x && min_y <= max_y);

    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            const auto key = to_key_int(x, y);
            for (const auto& [entity, other_pos] : cells[key]) {
                if (!pushed_entities.count(entity)) {
                    pushed_entities.insert(entity);
                    entities.push_back(entity);
                }
            }
        }
    }
}

std::vector<Entity> SpatialHash::get_entities(const AABB& box) {
    std::vector<Entity> nearby;
    get_entities(nearby, box);
    return nearby;
}

unsigned int SpatialHash::to_key(float x, float y) const {
    assert(x >= 0 && y >= 0 && "SpatialHash only supports non-negative coordinates");
    return to_key_int(static_cast<uint16_t>(x / cell_size), static_cast<uint16_t>(y / cell_size));
}

unsigned int SpatialHash::to_key_int(uint16_t gx, uint16_t gy) const {
    assert(gx < width && gy < height && "Grid coordinates out of bounds");
    return (static_cast<uint32_t>(gx)) * height + static_cast<uint32_t>(gy);
}
