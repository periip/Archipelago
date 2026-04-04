#include "spawn_point_generator.hpp"

#include <cmath>
#include <type_traits>

#include "common.hpp"
#include "map.hpp"
#include "randomizer.hpp"

void SpawnPointGenerator::initialize() {
    logger = Logger("SpawnPointGenerator", LoggerCategory::Core);
}

// TODO(Perry): creatures for now, resources later
vec2 SpawnPointGenerator::get_random_valid_point(const std::string& type, float min_distance, const vec2& player_pos) {
    std::vector<std::reference_wrapper<CreatureZone>> matching_zones;
    for (CreatureZone& zone : creature_zones) {
        if (zone.type == type) {
            matching_zones.push_back(std::ref(zone));
        }
    }

    if (matching_zones.empty()) {
        logger.error("No creature zones found for type: %s", type.c_str());
        return {-1.f, -1.f};
    }

    // Collect all available points with their source zone
    std::vector<std::pair<std::reference_wrapper<CreatureZone>, int>> available;
    for (CreatureZone& zone : matching_zones) {
        for (int i = 0; i < static_cast<int>(zone.cached_points.size()); i++) {
            // Skip points too close to player pos
            if (min_distance > 0.f) {
                const float min_dist_sq = min_distance * min_distance;
                if (distance2(zone.cached_points[i], player_pos) < min_dist_sq) {
                    continue;
                }
            }
            available.emplace_back(std::ref(zone), i);
        }
    }

    logger.info("Available cached points for type '%s': %d", type.c_str(), static_cast<int>(available.size()));
    if (available.empty()) {
        logger.error("No cached points remaining for type: %s", type.c_str());
        return {-1.f, -1.f};
    }

    const int pick = Randomizer::get_random_int(0, static_cast<int>(available.size() - 1));
    auto& [zone_ref, idx] = available[pick];
    CreatureZone& zone = zone_ref.get();

    const vec2 result = zone.cached_points[idx];
    zone.cached_points.erase(zone.cached_points.begin() + idx);

    return result;
}

std::vector<vec2> SpawnPointGenerator::generate_shuffled_points(CreatureZone& zone, const AABB& aabb, float scale,
                                                                float spacing, int max_count) {
    std::vector<ivec2> tiles = zone.cached_tiles;
    Randomizer::shuffle(tiles);

    std::vector<vec2> result;
    SpatialHash local_hash(TILE_SIZE);

    for (const ivec2& tile : tiles) {
        if (max_count > 0 && static_cast<int>(result.size()) >= max_count) {
            break;
        }

        const float offset_x = Randomizer::get_random_float(0.f, TILE_SIZE);
        const float offset_y = Randomizer::get_random_float(0.f, TILE_SIZE);
        const vec2 candidate = vec2(tile) * static_cast<float>(TILE_SIZE) + vec2(offset_x, offset_y);

        if (local_hash.has_neighbour(candidate, spacing)) {
            continue;
        }
        if (aabb.block_movement && spatial_hash.check_aabb_collision(candidate, aabb, scale, spacing)) {
            continue;
        }

        local_hash.insert(candidate);
        if (aabb.block_movement) {
            spatial_hash.insert_aabb(candidate, aabb, vec2(scale), spacing);
        }
        result.push_back(candidate);
    }

    return result;
}

template <typename ZoneT>
std::vector<vec2> SpawnPointGenerator::generate_points(std::vector<ZoneT>& zones, const std::string& type,
                                                       const AABB& aabb, float scale) {
    std::vector<vec2> selected_cells;
    bool found_zone = false;

    for (ZoneT& zone : zones) {
        if (zone.type != type) {
            continue;
        }
        found_zone = true;

        if (!zone.is_tiles_cached) {
            zone.cached_tiles = get_valid_tiles(zone, aabb, scale);
            if (zone.cached_tiles.empty()) {
                logger.error("No valid tiles found for zone type: %s", zone.type.c_str());
                return {};
            }
            zone.is_tiles_cached = true;
        }

        if (!zone.is_points_cached) {
            std::vector<vec2> valid_points;

            if constexpr (std::is_same_v<ZoneT, CreatureZone>) {
                // Shuffle-based for creatures
                valid_points = generate_shuffled_points(zone, aabb, scale, 16.f, zone.max_count);
            } else if constexpr (std::is_same_v<ZoneT, ResourceZone>) {
                // Keep Poisson for resources
                const std::vector<vec2> candidates = generate_poisson_disk(zone, aabb, scale, zone.density, -1);
                for (const auto& candidate : candidates) {
                    if (!aabb.block_movement || !spatial_hash.check_aabb_collision(candidate, aabb, scale, 32.f)) {
                        if (aabb.block_movement) {
                            spatial_hash.insert_aabb(candidate, aabb, vec2(scale), 32.f);
                        }
                        valid_points.push_back(candidate);
                    }
                }
            }

            zone.cached_points = valid_points;
            zone.is_points_cached = true;
        }

        selected_cells.insert(selected_cells.end(), zone.cached_points.begin(), zone.cached_points.end());
    }

    if (!found_zone) {
        logger.warn("No zones found for type: %s", type.c_str());
    }
    if (selected_cells.empty()) {
        logger.warn("No spawn points found for type: %s", type.c_str());
    } else {
        logger.info("Generated %d spawn points for type: %s", static_cast<int>(selected_cells.size()), type.c_str());
    }

    return selected_cells;
}

std::vector<vec2> SpawnPointGenerator::generate_creature_points(const std::string& type, const AABB& aabb,
                                                                float scale) {
    return generate_points(creature_zones, type, aabb, scale);
}

std::vector<vec2> SpawnPointGenerator::generate_resource_points(const std::string& type, const AABB& aabb,
                                                                float scale) {
    return generate_points(resource_zones, type, aabb, scale);
}

// Based off https://www.cs.ubc.ca/~rbridson/docs/bridson-siggraph07-poissondisk.pdf
// Will likely fail if there's too many invalid tiles
// TODO(Leave)(Perry): should factor in AABB checks for spatial hash, should be fine if there's enough spacing
std::vector<vec2> SpawnPointGenerator::generate_poisson_disk(const SpawnZone& zone, const AABB& aabb, float scale,
                                                             float density, int max_count) {
    // Density inversely proportional to spacing
    // const float min_spacing = max(16.f, static_cast<float>(zone.min_spacing));
    const float spacing = static_cast<float>(zone.min_spacing) / density;
    std::vector<vec2> accepted;
    std::vector<vec2> active;
    SpatialHash local_hash(TILE_SIZE);

    const std::vector<ivec2>& valid_tiles = zone.cached_tiles;

    if (valid_tiles.size() == 0) {
        return {};
    }
    // Find random valid first point
    const ivec2 random_tile_coord =
        valid_tiles[Randomizer::get_random_int(0, static_cast<int>(valid_tiles.size()) - 1)];
    const int random_offset_x = Randomizer::get_random_int(0, TILE_SIZE - 1);
    const int random_offset_y = Randomizer::get_random_int(0, TILE_SIZE - 1);
    const vec2 first = vec2(random_tile_coord) * static_cast<float>(TILE_SIZE) + vec2(random_offset_x, random_offset_y);

    accepted.push_back(first);
    active.push_back(first);
    local_hash.insert(first);

    while (!active.empty()) {
        if (max_count > 0 && static_cast<int>(accepted.size()) >= max_count) {
            logger.info("Reached max count of %d for zone type: %s", max_count, zone.type.c_str());
            break;
        }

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

            // TODO(Leave)(Perry): this only checks current position - should fix to use AABB later too, but redundant
            // since checked by is_valid_spawn
            if (local_hash.has_neighbour(candidate, spacing)) {
                continue;
            }

            local_hash.insert(candidate);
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
    const std::string map_layer = Map::get_instance()->get_tile_layer(pos);
    // TODO(Urgent)(Perry): I think this is wrong, have to test later. Doesn't seem to be making problems rn
    for (const std::string& layer : layers) {
        if (layer == map_layer) {
            return true;
        }
    }

    return false;
}

std::vector<ivec2> SpawnPointGenerator::get_valid_tiles(const SpawnZone& zone, const AABB& aabb, float scale) {
    std::vector<ivec2> valid_tiles;
    const int cols = static_cast<int>(zone.width / TILE_SIZE) + 1;
    const int rows = static_cast<int>(zone.height / TILE_SIZE) + 1;

    for (int i = 0; i < cols; i++) {
        for (int j = 0; j < rows; j++) {
            const float x = zone.x + static_cast<float>(i) * TILE_SIZE;
            const float y = zone.y + static_cast<float>(j) * TILE_SIZE;
            if (is_valid_spawn({x, y}, zone, aabb, scale)) {
                valid_tiles.push_back(Map::get_instance()->get_tile_coords(
                    {x, static_cast<float>(Map::get_instance()->get_map_height()) - y}));
            }
        }
    }
    return valid_tiles;
}

bool SpawnPointGenerator::is_valid_spawn(vec2 pos, const SpawnZone& zone, const AABB& aabb, float scale) {
    const vec2 top_left = aabb.top_left * scale;
    const vec2 top_right = aabb.top_right * scale;
    const vec2 bottom_left = aabb.bottom_left * scale;
    const vec2 bottom_right = aabb.bottom_right * scale;

    // const AABB scaled_aabb = {aabb.top_left * scale, aabb.top_right * scale, aabb.bottom_left * scale,
    //                         aabb.bottom_right * scale};

    const std::vector<vec2> check_points = {pos, pos + top_left, pos + top_right, pos + bottom_left,
                                            pos + bottom_right};

    for (const vec2& check_pos : check_points) {
        if (!is_valid_layer(check_pos, zone.layers)) {
            return false;
        }

        if (Map::get_instance()->check_partial(Map::get_instance()->get_tile_coords(check_pos))) {
            return false;
        }

        // TODO(Leave) Would prevent creatures spawning in stuff but this is super expensive function and REDUCES fps,
        // need more effiecent caching if (Map::get_instance()->is_collidable(scaled_aabb, pos)) {
        //     return false;
        // }
    }

    return true;
}

void SpawnPointGenerator::add_creature_zone(const CreatureZone& creature_zone) {
    creature_zones.push_back(creature_zone);
}

void SpawnPointGenerator::add_resource_zone(const ResourceZone& resource_zone) {
    resource_zones.push_back(resource_zone);
}

SpatialHash& SpawnPointGenerator::get_spatial_hash() {
    return spatial_hash;
}

const SpatialHash& SpawnPointGenerator::get_spatial_hash() const {
    return spatial_hash;
}

void SpawnPointGenerator::reset() {
    spatial_hash.clear();
}
