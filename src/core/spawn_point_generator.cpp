#include "spawn_point_generator.hpp"

#include <cmath>

#include "common.hpp"
#include "map.hpp"
#include "randomizer.hpp"

void SpawnPointGenerator::initialize() {
    logger = Logger("SpawnPointGenerator", LoggerCategory::Core);
}

// The opengl window background is lowkey green
std::vector<vec2> SpawnPointGenerator::generate_points(const std::string& type, const AABB& aabb, float scale) {
    std::vector<SpawnZone> spawn_zones = get_spawn_zones_by_type(type);

    if (spawn_zones.empty()) {
        return {};
    }

    // Build all candidate cells
    std::vector<vec2> candidate_cells;
    for (const SpawnZone& zone : spawn_zones) {
        auto zone_candidates =
            zone.category == "resource" ? generate_poisson_disk(zone, aabb, scale) : generate_random(zone, aabb, scale);
        candidate_cells.insert(candidate_cells.end(), zone_candidates.begin(), zone_candidates.end());
    }

    if (candidate_cells.empty()) {
        return {};
    }

    // Use a smaller spacing for cross-type checking (entities of different types can be closer)
    const float cross_type_spacing = 2.0f;
    std::vector<vec2> selected_cells;

    for (const auto& candidate : candidate_cells) {
        // Check against all previously spawned entities (from other types/calls)
        if (!spatial_hash.has_neighbour(candidate, cross_type_spacing)) {
            spatial_hash.insert(candidate);
            selected_cells.push_back(candidate);
        }
    }

    return selected_cells;
}

std::vector<vec2> SpawnPointGenerator::generate_random(const SpawnZone& zone, const AABB& aabb, float scale) {
    // Factor in density (lower density = larger spacing needed)
    std::vector<vec2> accepted;
    SpatialHash hash(TILE_SIZE);

    std::vector<ivec2> valid_tiles;
    for (float x = zone.x; x <= zone.x + zone.width; x += TILE_SIZE) {
        for (float y = zone.y; y <= zone.y + zone.height; y += TILE_SIZE) {
            if (is_valid_spawn({x, y}, zone, aabb, scale)) {
                // lmao I really gotta fix this height coordinate mismatch
                valid_tiles.push_back(
                    Map::get_instance()->get_tile_coords({x, Map::get_instance()->get_map_height() - y}));
            }
        }
    }

    const int max_entities = static_cast<int>(valid_tiles.size() * zone.density);

    const int MAX_ATTEMPTS = max_entities * 10;

    for (int k = 0; k < MAX_ATTEMPTS && static_cast<int>(accepted.size()) < max_entities; k++) {
        // Find random valid point
        ivec2 random_tile_coord = valid_tiles[Randomizer::get_random_int(0, static_cast<int>(valid_tiles.size()) - 1)];
        int random_offset_x = Randomizer::get_random_int(0, TILE_SIZE - 1);
        int random_offset_y = Randomizer::get_random_int(0, TILE_SIZE - 1);
        const vec2 candidate =
            vec2(random_tile_coord) * static_cast<float>(TILE_SIZE) + vec2(random_offset_x, random_offset_y);

        if (hash.has_neighbour(candidate, static_cast<float>(zone.min_spacing))) {
            continue;
        }

        hash.insert(candidate);
        accepted.push_back(candidate);
    }

    return accepted;
}

// based off https://www.cs.ubc.ca/~rbridson/docs/bridson-siggraph07-poissondisk.pdf
// This might fail if there's too many invalid tiles
std::vector<vec2> SpawnPointGenerator::generate_poisson_disk(const SpawnZone& zone, const AABB& aabb, float scale) {
    // Density inversely proportional to spacing
    float spacing = static_cast<float>(zone.min_spacing) / zone.density;
    std::vector<vec2> accepted;
    std::vector<vec2> active;
    SpatialHash hash(TILE_SIZE);

    std::vector<ivec2> valid_tiles;
    for (float x = zone.x; x <= zone.x + zone.width; x += TILE_SIZE) {
        for (float y = zone.y; y <= zone.y + zone.height; y += TILE_SIZE) {
            if (is_valid_spawn({x, y}, zone, aabb, scale)) {
                // lmao I really gotta fix this height coordinate mismatch
                valid_tiles.push_back(
                    Map::get_instance()->get_tile_coords({x, Map::get_instance()->get_map_height() - y}));
            }
        }
    }

    // Find random valid first point
    ivec2 random_tile_coord = valid_tiles[Randomizer::get_random_int(0, static_cast<int>(valid_tiles.size()) - 1)];
    int random_offset_x = Randomizer::get_random_int(0, TILE_SIZE - 1);
    int random_offset_y = Randomizer::get_random_int(0, TILE_SIZE - 1);
    vec2 first = vec2(random_tile_coord) * static_cast<float>(TILE_SIZE) + vec2(random_offset_x, random_offset_y);

    accepted.push_back(first);
    active.push_back(first);
    hash.insert(first);

    while (!active.empty()) {
        const int idx = Randomizer::get_random_int(0, static_cast<int>(active.size()) - 1);
        const vec2 origin = active[idx];

        bool found = false;

        // Try ATTEMPTS times to find valid point in radius r and 2r around origin
        const int ATTEMPTS = 30;
        for (int k = 0; k < ATTEMPTS; k++) {
            const vec2 candidate = random_annulus_point(origin, spacing);

            if (!in_zone(candidate, zone)) {
                continue;
            }

            if (!is_valid_spawn(candidate, zone, aabb, scale)) {
                continue;
            }

            if (hash.has_neighbour(candidate, spacing)) {
                continue;
            }

            hash.insert(candidate);
            accepted.push_back(candidate);
            active.push_back(candidate);
            found = true;
            break;
        }

        // If point too far or not valid, remove from active list
        if (!found) {
            active.erase(active.begin() + idx);
        }
    }

    return accepted;
}

bool SpawnPointGenerator::in_zone(const vec2& p, const SpawnZone& zone) const {
    return p.x >= zone.x && p.x <= zone.x + zone.width && p.y >= zone.y && p.y <= zone.y + zone.height;
}

vec2 SpawnPointGenerator::random_annulus_point(const vec2& origin, float radius) const {
    // Generate random point in ring between radius and 2*radius
    const float angle = Randomizer::get_random_float(0.f, 2.f * pi<float>());
    const float dist = Randomizer::get_random_float(radius, 2.f * radius);

    return {origin.x + dist * std::cos(angle), origin.y + dist * std::sin(angle)};
}

bool SpawnPointGenerator::is_valid_layer(vec2 pos, const std::vector<std::string>& layers) {
    bool is_valid = false;

    const ivec2 tile_coords = Map::get_instance()->get_tile_coords(pos);
    for (const std::string& layer : layers) {
        is_valid |= Map::get_instance()->get_tile_layer(tile_coords) == layer;
    }

    return is_valid;
}

bool SpawnPointGenerator::is_valid_spawn(vec2 pos, const SpawnZone& zone, const AABB& aabb, float scale) {
    const vec2 top_left = aabb.top_left * scale;
    const vec2 top_right = aabb.top_right * scale;
    const vec2 bottom_left = aabb.bottom_left * scale;
    const vec2 bottom_right = aabb.bottom_right * scale;

    std::vector<vec2> check_points = {pos + top_left, pos + top_right, pos + bottom_left, pos + bottom_right};

    for (const vec2& check_pos : check_points) {
        if (!is_valid_layer(check_pos, zone.layers)) {
            return false;
        }
    }

    return true;
}

void SpawnPointGenerator::add_spawn_zone(const SpawnZone& spawn_zone) {
    spawn_zones.push_back(spawn_zone);
}

std::vector<SpawnZone> SpawnPointGenerator::get_spawn_zones_by_type(const std::string& type) {
    std::vector<SpawnZone> result;
    for (const SpawnZone& zone : spawn_zones) {
        if (zone.type == type) {
            result.push_back(zone);
        }
    }

    return result;
}
